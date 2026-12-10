#pragma once

#include "../AA/include/AA/system/error.hpp"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>



constexpr uint32_t red(const uint32_t c) {
	return ((c >> 16)	& 0xFFu);
}

constexpr uint32_t green(const uint32_t c) {
	return ((c >> 8)	& 0xFFu);
}

constexpr uint32_t blue(const uint32_t c) {
	return ((c >> 0)	& 0xFFu);
}

template<std::integral X>
constexpr X random(const X x) {
	return aa::sign_cast<X>(SDL_rand(aa::sign_cast<int32_t>(x)));
}

template<std::same_as<void> = void>
constexpr std::optional<SDL_Rect> get_text_bbox(TTF_Font * const font, const std::string_view text) {
	using metrics_t = aa::quintet<int>;
	constexpr auto [...I] = aa::get_index_sequence<aa::get_tuple_size<metrics_t>()>();

	int text_w = 0, left = 0, top = aa::numeric_min, bottom = aa::numeric_max;
	const char * pstr = text.data();

	while (const uint32_t codepoint = SDL_StepUTF8(&pstr, nullptr)) {
		const std::optional metrics = aa::make_opt([&](metrics_t & m) {
			return TTF_GetGlyphMetrics(font, codepoint, &m[aa::get_cw<I>()]...);
		});
		if (!metrics) return std::nullopt;
		const auto & [min_x, max_x, min_y, max_y, advance] = *metrics;

		if (!text_w) {
			text_w += advance - min_x;
			left = min_x;
		} else if (pstr == text.end()) {
			text_w += max_x;
		} else {
			text_w += advance;
		}
		bottom = std::ranges::min(bottom, min_y);
		top = std::ranges::max(top, max_y);
	}

	return SDL_Rect{left, TTF_GetFontAscent(font) - top, text_w, top - bottom};
}

constexpr std::optional<SDL_DateTime> get_current_date() {
	return aa::make_opt([](SDL_Time & current_time) static { return SDL_GetCurrentTime(&current_time); })
		.and_then([](const SDL_Time current_time) static { return
			aa::make_opt([&](SDL_DateTime & current_date) { return SDL_TimeToDateTime(current_time, &current_date, true); }); });
}

namespace error_kind {
	constexpr std::string_view start = "Program start";
	constexpr std::string_view end = "Program end";
	constexpr std::string_view ignore = "";
	constexpr std::string_view bad_argv = "Wrong parameters provided to program";

	constexpr std::string_view none;
	constexpr std::string_view bad_log = "Could not open the log file";
	constexpr std::string_view bad_data = "Data is incorrect";
	constexpr std::string_view bad_color = "Failed to find a valid color";
	constexpr std::string_view bad_thread = "Thread failed";
}

// TODO: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p3861r0.pdf
template<const std::string_view & ERROR_MSG = error_kind::none, aa::not_cvr_bool_testable C, aa::unwrappable_for_log F = std::identity>
constexpr auto E(
	C && cond,
	F && f = aa::default_value,
	const SDL_LogCategory category = SDL_LogCategory::SDL_LOG_CATEGORY_APPLICATION,
	const SDL_LogPriority priority = SDL_LogPriority::SDL_LOG_PRIORITY_ERROR,
	std::source_location && l = std::source_location::current())
{
	using namespace error_kind;
	constexpr bool CHECKING_ERROR = !aa::get_index_alike<&ERROR_MSG, &start, &end, &ignore, &bad_argv, &bad_log>().has_value();

	const auto inner_f = ([&] {
		if constexpr (ERROR_MSG.data() != nullptr && ERROR_MSG.size() != 0) {
			SDL_SetError("%s", ERROR_MSG.data());
		}
		std::print("{}. Category: {}. Priority: {}. ",
			SDL_GetError(), aa::unsign(category), aa::unsign(priority));

		aa::unwrap_log(aa::with_stacktrace<CHECKING_ERROR>(AA_FWD(f)));
	});

	if constexpr (!CHECKING_ERROR) {
		return aa::alway_opt(std::move(cond), inner_f, stdout, std::move(l));
	} else {
		return aa::alway_exp(std::move(cond), SDL_APP_FAILURE, inner_f, stdout, std::move(l));
	}
}
