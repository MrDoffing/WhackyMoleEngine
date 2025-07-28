#pragma once
#include <functional>
namespace xtd	// extended template std library
{
	// Define a concept to check if a type T is a container
	template<typename T>
	concept Container = requires(T a) {
		typename T::value_type; // Must have a nested value_type
		typename T::iterator;   // Must have a nested iterator type
		{ a.begin() } -> std::input_iterator; // Must have a begin() returning an iterator
		{ a.end() } -> std::sentinel_for<decltype(a.begin())>; // Must have an end() matching the iterator type
	};

	template <typename T, typename Function>
	void find_do(Container auto& container, T& value, Function func) {
		auto it = std::ranges::find(container, value);
		if (it != container.end())
			func(*it);
	}

	template <typename Predicate, typename Function>
	void find_if_do(Container auto& container, Predicate pred, Function func) {
		auto it = std::ranges::find_if(container, pred);
		if (it != container.end())
			func(*it);
	}

	// Returns bool if find is successful
	template <typename T>
	bool contains(const Container auto& container, T value) {
		return std::ranges::find(container, value) != container.end();
	}

	template <typename Predicate>
	bool contains_if(const Container auto& container, Predicate pred) {
		return std::ranges::find_if(container, pred) != container.end();
	}



	template <typename T, typename R, typename Projection = std::identity>
	// requires following syntax to be valid. This makes compilation syntax errors occur 
	// where we call this function, instead of within this funciton, which makes debugging easier.
		requires (requires (std::vector<T> vec, T elem, R value, Projection proj)
	{
		{ vec.push_back(value) };
		{ std::invoke(proj, elem) == value };
	})
		void uniquePushBack(std::vector<T>& vec, const R& value, Projection proj = Projection{})
	{
		const bool isUnique = !contains_if(vec, [&proj, &value](const T& elem)
			{ return std::invoke(proj, elem) == value;	});

		if (isUnique)
		{
			vec.push_back(value);
		}
	}


	// available in c++23
	template<typename EnumT>
	constexpr auto to_underlying(EnumT e)
	{
		return static_cast<std::underlying_type_t<EnumT>>(e);
	}
		
	auto incrementEnum(auto e, int increment = 1)
		requires std::is_enum_v<decltype(e)> &&
		requires {decltype(e)::LENGTH; }
	{
		const auto temp = to_underlying(e) + increment;
		constexpr auto length = to_underlying(decltype(e)::LENGTH);
		return static_cast<decltype(e)>((temp + length) % length);
	}
}