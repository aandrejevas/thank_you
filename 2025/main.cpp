#define SDL_MAIN_USE_CALLBACKS true
#include <SDL3/SDL_main.h>

#include "application.hpp"



template<auto F, class T = aa::member_pointer_class_t<aa::t<F>>, class... A>
	requires (aa::get_index<F, &T::init, &T::event, &T::iterate, &T::quit>().has_value())
constexpr decltype(auto) process(void * const appstate, A&&... args)
{
	T & app = *std::bit_cast<T *>(appstate);

	if constexpr (aa::get_index<F, &T::quit>().has_value()) {
		(app.*F)(AA_FWD(args)...);
		return *std::bit_cast<aa::aligned_storage<T> *>(appstate);

	} else {
		switch ((app.*F)(AA_FWD(args)...))
		{
		case SDL_APP_CONTINUE:
			return SDL_APP_CONTINUE;

		case SDL_APP_SUCCESS:
			return (app.cleanup() == SDL_APP_FAILURE ? SDL_APP_FAILURE : SDL_APP_SUCCESS);

		case SDL_APP_FAILURE:
			return (app.cleanup(), SDL_APP_FAILURE);

		default:
			std::unreachable();
		}
	}
}


constexpr SDL_AppResult SDL_AppInit(void ** const appstate, const int argc, char ** const argv)
{
	constinit static aa::aligned_storage<application> buffer;

	return process<&application::init>((*appstate = buffer.construct()), argc, argv);
}


constexpr SDL_AppResult SDL_AppEvent(void * const appstate, SDL_Event * const event)
{
	return process<&application::event>(appstate, *event);
}


constexpr SDL_AppResult SDL_AppIterate(void * const appstate)
{
	return process<&application::iterate>(appstate);
}


constexpr void SDL_AppQuit(void * const appstate, const SDL_AppResult result)
{
	process<&application::quit>(appstate, result).destroy();

	while (TTF_WasInit()) {
		TTF_Quit();
	}
}
