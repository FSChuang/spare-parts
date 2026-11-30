#include "Engine/Input/InputManager.h"

#include <SDL3/SDL.h>

namespace Engine
{
	void InputManager::ProcessEvent(const SDL_Event& event)
	{
		if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
		{
			m_JustPressedThisFrame[event.key.scancode] = true;
		}
	}

	void InputManager::Update()
	{
		m_JustPressedThisFrame.fill(false);
	}

	bool InputManager::IsKeyPressed(SDL_Scancode key) const
	{
		const bool* keyboardState = SDL_GetKeyboardState(nullptr);
		return keyboardState[key];
	}

	bool InputManager::IsKeyJustPressed(SDL_Scancode key) const
	{
		return m_JustPressedThisFrame[key];
	}

	bool InputManager::IsChordJustPressed(std::initializer_list<SDL_Scancode> keys) const
	{
		if (keys.size() == 0)
		{
			return false;
		}
		if (keys.size() == 1)
		{
			return IsKeyJustPressed(*keys.begin());
		}

		const bool* keyboardState = SDL_GetKeyboardState(nullptr);
		bool memberJustPressed = false;
		for (SDL_Scancode key : keys)
		{
			if (!keyboardState[key])
			{
				return false;
			}
			memberJustPressed = memberJustPressed || m_JustPressedThisFrame[key];
		}
		return memberJustPressed;
	}
}
