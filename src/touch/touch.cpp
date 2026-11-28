/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file touch.cpp Dispatch SDL finger events to the active touch backend. */

#include "../stdafx.h"
#include "../gfx_func.h"
#include "../gamepad/actions.h"
#include "../gamepad/controller_config.h"  // _controller_file
#include "../gamepad/gamepad.h"            // GetGamepadSelection()
#include "touch.h"
#include "touch_absolute.h"
#include "touch_trackpad.h"
#include "../ini_type.h"

#include "../safeguards.h"

/** Active touch feature set. Default set by TouchInit from controller.cfg or controller profile. */
static TouchMode _touch_mode = TouchMode::Absolute;
static TouchTrackpad _touch_trackpad;

/** Initialise the touch backend: load the persisted mode or default to working Absolute taps. */
void TouchInit()
{
	bool have_saved_mode = false;

	IniFile ini{};
	ini.LoadFromDisk(_controller_file, Subdirectory::None);

	if (const IniGroup *settings = ini.GetGroup("controller")) {
		if (const IniItem *item = settings->GetItem("touch_mode")) {
			if (item->value.has_value()) {
				int val = 0;
				for (char c : *item->value) {
					if (c < '0' || c > '9') break;
					val = val * 10 + (c - '0');
				}
				if (val >= 0 && val <= 2) {
					/* T2 briefly persisted `Disabled = 2`; it meant Absolute, not no touch. */
					_touch_mode = val == 2 ? TouchMode::Absolute : static_cast<TouchMode>(val);
					have_saved_mode = true;
				}
			}
		}
	}

	if (!have_saved_mode) {
		/* A controller profile is authoritative and implies Absolute; no controller gets gestures. */
		_touch_mode = GetGamepadSelection() >= 0 ? TouchMode::Absolute : TouchMode::Trackpad;
	}

	TouchAbsoluteReset();
	_touch_trackpad.Initialize();
}

/**
 * Handle an SDL finger event for the active touch mode.
 * @param ev Event from the SDL event loop.
 */
void TouchHandleEvent(const SDL_Event &ev)
{
	switch (ev.type) {
		case SDL_FINGERDOWN:
		case SDL_FINGERMOTION:
		case SDL_FINGERUP:
			break;
		default:
			return;
	}

	switch (_touch_mode) {
		case TouchMode::Absolute:
			NotifyTouchActivity();
			TouchAbsoluteHandleEvent(ev);
			break;

		case TouchMode::Trackpad:
			_touch_trackpad.HandleEvent(ev);
			break;
	}

	_cursor.in_window = true;
}

/** Handle timed touch work; the absolute backend is event-driven only. */
void TouchTick()
{
	if (_touch_mode == TouchMode::Trackpad) _touch_trackpad.Tick();
}

/** @return The active touch feature set. */
TouchMode TouchGetMode()
{
	return _touch_mode;
}

/** Set the active touch feature set. */
void TouchSetMode(TouchMode mode)
{
	_touch_mode = mode;
	TouchAbsoluteReset();
	if (mode == TouchMode::Trackpad) _touch_trackpad.Initialize();
}

/** Persist the current touch mode to controller.cfg. */
void TouchSaveMode()
{
	IniFile ini{};
	ini.LoadFromDisk(_controller_file, Subdirectory::None);
	IniGroup &settings = ini.GetOrCreateGroup("controller");
	settings.GetOrCreateItem("touch_mode").SetValue(fmt::format("{}", static_cast<int>(_touch_mode)));
	ini.SaveToDisk(_controller_file);
}
