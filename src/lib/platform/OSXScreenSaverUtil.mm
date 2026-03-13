/*
 * barrier -- mouse and keyboard sharing utility
 * Copyright (C) 2004 Chris Schoeneman, Nick Bolton, Sorin Sbarnea
 * 
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 * 
 * This package is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#import "platform/OSXScreenSaverUtil.h"

#import <Foundation/NSAutoreleasePool.h>

//
// screenSaverUtil functions
//
// ScreenSaver.framework was removed in macOS 26 (Tahoe).
// These functions are stubbed out as no-ops since the framework
// is no longer available. Screen saver sync is non-functional
// but all other KVM features work correctly.
//

void*
screenSaverUtilCreatePool()
{
	return [[NSAutoreleasePool alloc] init];
}

void
screenSaverUtilReleasePool(void* pool)
{
	[(NSAutoreleasePool*)pool release];
}

void*
screenSaverUtilCreateController()
{
	return nullptr;
}

void
screenSaverUtilReleaseController(void* controller)
{
	(void)controller;
}

void
screenSaverUtilEnable(void* controller)
{
	(void)controller;
}

void
screenSaverUtilDisable(void* controller)
{
	(void)controller;
}

void
screenSaverUtilActivate(void* controller)
{
	(void)controller;
}

void
screenSaverUtilDeactivate(void* controller, int isEnabled)
{
	(void)controller;
	(void)isEnabled;
}

int
screenSaverUtilIsActive(void* controller)
{
	(void)controller;
	return 0;
}
