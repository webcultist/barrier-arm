/*
 * barrier -- mouse and keyboard sharing utility
 * Copyright (C) 2012-2016 Symless Ltd.
 * Copyright (C) 2004 Chris Schoeneman
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 *
 * This package is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "platform/OSXEventQueueBuffer.h"

#include "base/Event.h"
#include "base/IEventQueue.h"

//
// EventQueueTimer
//

class EventQueueTimer { };

//
// OSXEventQueueBuffer
//
// On macOS 26 (Tahoe), the Carbon event queue has two problems:
// 1. PostEventToQueue from a worker thread does not reliably wake up
//    ReceiveNextEvent sleeping on the main thread.
// 2. The Carbon queue can be flooded with system events (mouse moves)
//    that starve Barrier's internal events (socket I/O).
//
// To fix both issues, Barrier internal events bypass the Carbon queue
// entirely and use an internal std::deque + condition_variable.
// System events still come through the Carbon queue.
//

OSXEventQueueBuffer::OSXEventQueueBuffer(IEventQueue* events) :
    m_event(NULL),
    m_eventQueue(events),
    m_carbonEventQueue(NULL)
{
    // do nothing
}

OSXEventQueueBuffer::~OSXEventQueueBuffer()
{
    // release the last event
    if (m_event != NULL) {
        ReleaseEvent(m_event);
    }
}

void
OSXEventQueueBuffer::init()
{
    m_carbonEventQueue = GetCurrentEventQueue();
}

void
OSXEventQueueBuffer::waitForEvent(double timeout)
{
    // Wait for either a Barrier internal event (via condition variable)
    // or a Carbon system event (via ReceiveNextEvent), whichever comes first.
    // Use a short poll to check both sources.
    {
        std::unique_lock<std::mutex> lock(m_userMutex);
        if (!m_userQueue.empty()) {
            return;  // already have a user event
        }
        // Wait briefly for a user event
        m_userCond.wait_for(lock, std::chrono::milliseconds(5));
        if (!m_userQueue.empty()) {
            return;
        }
    }

    // No user event arrived, briefly check Carbon queue
    EventRef event;
    ReceiveNextEvent(0, NULL, 0.0, false, &event);
}

IEventQueueBuffer::Type
OSXEventQueueBuffer::getEvent(Event& event, UInt32& dataID)
{
    // release the previous event
    if (m_event != NULL) {
        ReleaseEvent(m_event);
        m_event = NULL;
    }

    // Check internal user event queue first (highest priority)
    {
        std::lock_guard<std::mutex> lock(m_userMutex);
        if (!m_userQueue.empty()) {
            dataID = m_userQueue.front();
            m_userQueue.pop_front();
            return kUser;
        }
    }

    // No user events, check Carbon queue for system events
    OSStatus error = ReceiveNextEvent(0, NULL, 0.0, true, &m_event);

    if (error == eventLoopQuitErr) {
        event = Event(Event::kQuit);
        return kSystem;
    }
    else if (error != noErr) {
        return kNone;
    }
    else {
        UInt32 eventClass = GetEventClass(m_event);
        switch (eventClass) {
        case 'Syne':
            // Legacy path: shouldn't happen with new code, but handle it
            dataID = GetEventKind(m_event);
            return kUser;

        default:
            event = Event(Event::kSystem,
                        m_eventQueue->getSystemTarget(), &m_event);
            return kSystem;
        }
    }
}

bool
OSXEventQueueBuffer::addEvent(UInt32 dataID)
{
    // Add to internal queue and signal the condition variable.
    // This is called from the socket multiplexer thread and must
    // reliably wake up the main event loop.
    std::lock_guard<std::mutex> lock(m_userMutex);
    m_userQueue.push_back(dataID);
    m_userCond.notify_one();
    return true;
}

bool
OSXEventQueueBuffer::isEmpty() const
{
    // Check internal queue first
    {
        std::lock_guard<std::mutex> lock(m_userMutex);
        if (!m_userQueue.empty()) {
            return false;
        }
    }

    // Check Carbon queue
    EventRef event;
    OSStatus status = ReceiveNextEvent(0, NULL, 0.0, false, &event);
    return (status == eventLoopTimedOutErr);
}

EventQueueTimer*
OSXEventQueueBuffer::newTimer(double, bool) const
{
    return new EventQueueTimer;
}

void
OSXEventQueueBuffer::deleteTimer(EventQueueTimer* timer) const
{
    delete timer;
}
