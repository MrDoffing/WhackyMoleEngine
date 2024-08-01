#pragma once
#include <functional>
namespace xtd	// extended std
{
	template <typename Container, typename T, typename Function>
	void find_do(Container& container, T& value, Function func) {
		auto it = std::find(container.begin(), container.end(), value);
		if (it != container.end())
			func(*it);
	}

	template <typename Container, typename Predicate, typename Function>
	void find_if_do(Container& container, Predicate pred, Function func) {
		auto it = std::find_if(container.begin(), container.end(), pred);
		if (it != container.end())
			func(*it);
	}

	// Returns bool if find is successful
	template <typename Container, typename T>
	bool find_bool(Container& container, T value) {
		auto it = std::find(container.begin(), container.end(), value);
		return (it != container.end());
	}

	template <typename Container, typename Predicate>
	bool find_if_bool(Container& container, Predicate pred) {
		auto it = std::find_if(container.begin(), container.end(), pred);
		return (it != container.end());
	}



	template <typename T, typename R, typename Projection = std::identity>
	void uniquePushBack(std::vector<T>& vec, const R& value, Projection proj = Projection{})
	{
		const bool isUnique = !find_if_bool(vec, [&proj, &value](const T& elem)
			{ return std::invoke(proj, elem) == value;	});

		if (isUnique)
		{
			vec.push_back(value);
		}
	}
}