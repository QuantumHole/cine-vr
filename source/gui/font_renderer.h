// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FONT_RENDERER_H
#define FONT_RENDERER_H

#include <string>
#include <vector>
#include <stdint.h>
#include <ft2build.h>
#include FT_FREETYPE_H

/** Loads system fonts and rasterizes text into an image buffer. */
class FontRenderer
{
	private:
		/** Singleton instance, created on first access. */
		static FontRenderer* m_instance;

		/** FreeType library handle used to load font faces. */
		FT_Library m_library;
		/** Currently loaded FreeType font face. */
		FT_Face m_face;

		/** Initializes the FreeType library. */
		FontRenderer(void);
		/** Copy construction is disabled for this singleton.
		 * @param other Renderer instance that would otherwise be copied
		 */
		FontRenderer(const FontRenderer& other);
		/** Copy assignment is disabled for this singleton.
		 * @param other Renderer instance whose state would otherwise be assigned
		 * @return Reference to this renderer (assignment is unavailable)
		 */
		FontRenderer& operator=(const FontRenderer& other);

		/** find installed font by name.
		 * @param fontname preferred font name, e.g. "Liberation Sans" or "DejaVu Sans".
		 * @return file path to the installed font file.
		 */
		std::string find_font(const std::string& fontname) const;

	public:
		/** Font size, in pixels, used when rasterizing text. */
		static const size_t font_size;

		/** Returns the singleton font renderer, creating it on first access.
		 * @return Reference to the shared font renderer
		 */
		static FontRenderer& instance(void);
		/** Releases the loaded font face and FreeType library. */
		~FontRenderer(void);

		/** initializes a font found on the system.
		 * @param fontname preferred font name, e.g. "Liberation Sans" or "DejaVu Sans".
		 */
		void load_font(const std::string& fontname);
		/** Rasterizes text into a 32-bit pixel image.
		 * @param text UTF-8 text to render
		 * @param image Receives the rendered pixel data
		 */
		void render_text(const std::string& text, std::vector<uint32_t>& image) const;
};

#endif
