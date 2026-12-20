// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PROJECTION_H
#define PROJECTION_H

#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "opengl/vertex.h"

/** Stores projection settings and generates geometry for video display surfaces.
 *
 * @par Projection options
 * | Projection | Tiling | Angle | Zoom | Stretch | HMD behavior |
 * | --- | --- | --- | --- | --- | --- |
 * | FLAT | MONO, LEFT_RIGHT, TOP_BOTTOM | horizontal viewing angle | Screen distance | Fix aspect ratio | Free movement |
 * | CYLINDER | MONO, LEFT_RIGHT, TOP_BOTTOM | Cylinder section | Screen distance | Fix aspect ratio | Free movement |
 * | SPHERE | MONO, LEFT_RIGHT, TOP_BOTTOM | Longitude section of sphere | Screen distance | - | Geometry follows HMD |
 * | FISHEYE | MONO, LEFT_RIGHT, TOP_BOTTOM | Longitude section of sphere | Screen distance | - | Geometry follows HMD |
 * | CUBE_MAP | CUBE_MAP_MONO, CUBE_MAP_STEREO | - | - | - | Geometry follows HMD |
 */
class Projection
{
	public:
		/** Video texture layouts supported by the projection system. */
		typedef enum
		{
			TILE_MONO,             ///< One monoscopic image.
			TILE_LEFT_RIGHT,       ///< Left and right eye images side by side.
			TILE_TOP_BOTTOM,       ///< Left and right eye images stacked vertically.
			TILE_CUBE_MAP_MONO,    ///< One monoscopic cube-map image.
			TILE_CUBE_MAP_STEREO,  ///< Stereo cube-map image layout.
			NUM_TILINGS            ///< Number of supported tiling modes.
		}
		video_tiling_t;

		/** Projection surfaces supported for displaying video. */
		typedef enum
		{
			PROJECTION_FLAT,      ///< Flat plane.
			PROJECTION_CYLINDER,  ///< Cylindrical curved plane.
			PROJECTION_SPHERE,    ///< Spherical surface.
			PROJECTION_FISHEYE,   ///< Fisheye surface.
			PROJECTION_CUBE_MAP,  ///< Cube-map surface.
			NUM_PROJECTIONS       ///< Number of supported projection modes.
		}
		video_projection_t;

		/** Initializes projection settings to their defaults. */
		Projection(void);

		/** Sets the projection surface.
		 * @param p Projection mode to use
		 */
		void set_projection(const video_projection_t p);

		/** Sets the video texture layout.
		 * @param t Tiling mode to use
		 */
		void set_tiling(const video_tiling_t t);

		/** Sets the projection field of view.
		 * @param a Projection angle in radians
		 */
		void set_angle(const float a); /* angle given in radians */

		/** Sets the projection zoom factor.
		 * @param z Zoom factor
		 */
		void set_zoom(const float z);

		/** Sets the source image aspect ratio.
		 * @param a Width-to-height aspect ratio
		 */
		void set_aspect(const float a);

		/** Sets whether the source image is stretched to fill the projection.
		 * @param s True to stretch the image
		 */
		void set_stretch(const bool s);

		/** Sets whether left and right eye images are exchanged.
		 * @param e True to switch the eye images
		 */
		void set_switch_eyes(const bool e);

		/** Forces monoscopic display.
		 * @param m True to use monoscopic rendering
		 */
		void set_mono(const bool m);

		/** Returns the active projection mode.
		 * @return Current projection type
		 */
		video_projection_t projection(void) const;

		/** Returns the active texture tiling mode.
		 * @return Current tiling type
		 */
		video_tiling_t tiling(void) const;

		/** Returns the projection angle.
		 * @return Projection angle in radians
		 */
		float angle(void) const; /* angle given in radians */

		/** Returns the current zoom factor.
		 * @return Zoom factor
		 */
		float zoom(void) const;

		/** Returns whether the image is stretched.
		 * @return True when stretching is enabled
		 */
		bool stretch(void) const;

		/** Returns whether the eye images are switched.
		 * @return True when eye switching is enabled
		 */
		bool switch_eyes(void) const;

		/** Returns whether monoscopic display is forced.
		 * @return True when monoscopic rendering is enabled
		 */
		bool mono(void) const;

		/** Reports whether the displayed surface should follow HMD movement.
		 * @return True when the projection follows the HMD
		 */
		bool follow_hmd(void) const;

		/** Maps a cursor position to coordinates on the current projection.
		 * @param mouse Cursor coordinates to map; overwritten with the mapped position
		 */
		void map_cursor(glm::vec2& mouse) const;

		/** Returns the scale from normalized coordinates to the current projection.
		 * @return Horizontal and vertical unit scale
		 */
		glm::vec2 unit_scale(void) const;

		/** Generates vertices and indices for the selected projection surface.
		 * @return Pair containing projection vertices and their indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection(void) const;

	private:
		video_projection_t m_projection; ///< Active projection surface.
		video_tiling_t m_tiling;         ///< Active video texture layout.
		float m_angle;                   ///< Projection angle in radians.
		float m_zoom;                    ///< Projection zoom factor.
		float m_aspect;                  ///< Source image aspect ratio.
		size_t m_details;                ///< Tessellation detail level for generated geometry.
		bool m_stretch;                  ///< Whether to stretch the source image to fill the projection.
		bool m_switch_eyes;              ///< Whether to exchange left and right eye images.
		bool m_mono;                     ///< Whether monoscopic display is forced.

		/** Generates geometry for the flat projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_flat(void) const;

		/** Generates geometry for the cylindrical projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_cylinder(void) const;

		/** Generates geometry for the spherical projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_sphere(void) const;

		/** Generates geometry for the fisheye projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_fisheye(void) const;

		/** Generates geometry for a monoscopic cube-map projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_cubemap_mono(void) const;

		/** Generates geometry for a stereoscopic cube-map projection.
		 * @return Pair containing vertices and indices
		 */
		std::pair<std::vector<Vertex>, std::vector<GLuint> > setup_projection_cubemap_stereo(void) const;
};

#endif
