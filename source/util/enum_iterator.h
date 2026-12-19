// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ENUM_ITERATOR_H
#define ENUM_ITERATOR_H

#include <type_traits>
#include <stddef.h>

template <typename C, C beginVal, C endVal>
/** Iterator for traversing a contiguous range of enum values. */
class EnumIterator
{
	private:
		/** Underlying integer type of the enumerated type. */
		typedef typename std::underlying_type<C>::type val_t;

		/** Current enum value represented as an integer. */
		int val;

	public:
		/** Returns the number of values in the configured half-open enum range.
		 * @return Number of enum values from beginVal up to, but not including, endVal
		 */
		static size_t size(void);

		/** Constructs an iterator positioned at an enum value.
		 * @param f Initial enum value
		 */
		explicit EnumIterator(const C& f);

		/** Constructs an iterator at the beginning of the configured range. */
		explicit EnumIterator(void);

		/** Advances the iterator to the next enum value.
		 * @return Reference to this iterator
		 */
		EnumIterator& operator++(void);

		/** Returns the enum value at the current position.
		 * @return Current enum value
		 */
		C operator*(void);

		/** Returns an iterator positioned at the start of the configured range.
		 * @return Beginning iterator
		 */
		EnumIterator begin();

		/** Returns the end sentinel for the configured range.
		 * @return End iterator
		 */
		EnumIterator end();

		/** Compares this iterator with another iterator.
		 * @param i Iterator to compare with
		 * @return True when the iterators refer to different positions
		 */
		bool operator!=(const EnumIterator& i) const;
};

#endif
