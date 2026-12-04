// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef IMAGE_DATA_H
#define IMAGE_DATA_H

#include <stdint.h>
#include <string>
#include <vector>

/** Loads supported raster image files into a byte pixel buffer. */
class ImageFile
{
	private:
		uint32_t m_width; ///< Image width in pixels.
		uint32_t m_height; ///< Image height in pixels.
		uint16_t m_bits_per_pixel; ///< Number of bits per pixel in the loaded image.
		std::vector<uint8_t> m_pixels; ///< Decoded image pixel data.

		/** Extracts the extension from an image filename.
		 * @param file_name Image filename or path
		 * @return Extension without the leading dot
		 */
		std::string file_extension(const std::string& file_name) const;
		/** Decodes a BMP file into the image pixel buffer.
		 * @param file_name Path to the BMP file
		 */
		void load_bmp(const std::string& file_name);
		/** Decodes a TGA file into the image pixel buffer.
		 * @param file_name Path to the TGA file
		 */
		void load_tga(const std::string& file_name);
		/** Decodes a PNG file into the image pixel buffer.
		 * @param file_name Path to the PNG file
		 */
		void load_png(const std::string& file_name);
		/** Decodes a JPEG file into the image pixel buffer.
		 * @param file_name Path to the JPEG file
		 */
		void load_jpg(const std::string& file_name);

	public:
		/** Loads and decodes the image at the specified path.
		 * @param file_name Path to a supported image file
		 */
		explicit ImageFile(const std::string& file_name);

		/** Returns the decoded pixel data.
		 * @return Constant reference to the pixel byte array
		 */
		const std::vector<uint8_t>& pixels(void) const;
		/** Returns the image width.
		 * @return Width in pixels
		 */
		uint32_t width(void) const;
		/** Returns the image height.
		 * @return Height in pixels
		 */
		uint32_t height(void) const;
		/** Returns the image color depth.
		 * @return Bits per pixel
		 */
		size_t bpp(void) const;
};

#endif
