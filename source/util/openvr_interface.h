// SPDX-FileCopyrightText: 2025, 2026 QuantumHole <QuantumHole@github.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OPENVR_INTERFACE_H
#define OPENVR_INTERFACE_H

#include <GL/gl.h>
#include <openvr/openvr.h>

// #define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <set>
#include <vector>
#include <map>

/** Wraps OpenVR system, compositor, pose, action-input, and haptic interfaces. */
class OpenVRInterface
{
	public:
		/** Application input and haptic actions exposed by this interface. */
		typedef enum
		{
			INPUT_GRIP,               ///< Grip button state.
			INPUT_MENU,               ///< Menu button state.
			INPUT_SYSTEM,             ///< System button state.
			INPUT_PADCLICK,           ///< Touchpad click state.
			INPUT_ANALOG,             ///< Analog touchpad input.
			INPUT_TRIGGER,            ///< Trigger button state.
			INPUT_TRIGGER_VALUE,      ///< Analog trigger value.
			HAPTIC_LEFT,              ///< Left-controller haptic output.
			HAPTIC_RIGHT              ///< Right-controller haptic output.
		}
		input_action_t;

		/** Press and release edges for a digital control. */
		typedef struct
		{
			bool pressed;             ///< True when the control was pressed.
			bool released;            ///< True when the control was released.
		}
		button_state_t;

		/** Digital button state combined with an analog value. */
		typedef struct
		{
			button_state_t button;    ///< Digital press and release state.
			float value;              ///< Analog control value.
		}
		throttle_state_t;

		/** Touchpad click, touch, and position state. */
		struct pad_state_t
		{
			button_state_t button = {false, false}; ///< Click press and release state.
			bool touched = false;                   ///< Whether the touchpad is currently touched.
			glm::vec2 position = {0.0f, 0.0f};      ///< Normalized touchpad position.
		};

		/** Snapshot of the controller inputs used by the application. */
		struct input_state_t
		{
			button_state_t system = {};            ///< System button state.
			button_state_t menu = {};              ///< Menu button state.
			button_state_t grip = {};              ///< Grip button state.
			throttle_state_t trigger = {{}, 0.0f}; ///< Trigger button and analog value.
			pad_state_t pad = {};                  ///< Touchpad state.
		};

		/** Constructs an uninitialized OpenVR interface wrapper. */
		OpenVRInterface(void);

		/** Shuts down OpenVR if it was initialized. */
		~OpenVRInterface(void);

		/** Initializes OpenVR system, input, and compositor interfaces. */
		void init(void);

		/** Shuts down OpenVR and clears interface state. */
		void shutdown(void);

		/** Returns the recommended render-target dimensions.
		 * @return Recommended width and height in pixels
		 */
		glm::uvec2 render_target_size(void) const;

		/** Reads the latest tracked-device poses from the compositor. */
		void read_poses(void);

		/** Returns the currently connected tracked devices.
		 * @return Set of tracked-device indices
		 */
		std::set<vr::TrackedDeviceIndex_t> devices(void) const;

		/** Returns the display name for a tracked device.
		 * @param device Tracked-device index
		 * @return Device name, or an empty string when unavailable
		 */
		std::string name(const vr::TrackedDeviceIndex_t device) const;

		/** Returns the projection matrix for one eye.
		 * @param eye HMD eye
		 * @return Eye projection matrix
		 */
		glm::mat4 projection(const vr::Hmd_Eye eye) const;

		/** Returns the view matrix for one eye.
		 * @param eye HMD eye
		 * @return Eye view matrix
		 */
		glm::mat4 view(const vr::Hmd_Eye eye) const;

		/** Returns the latest pose for a tracked device.
		 * @param device Tracked-device index
		 * @return Device pose matrix
		 */
		glm::mat4 pose(const vr::TrackedDeviceIndex_t device) const;

		/** Returns the latest controller state for a tracked device.
		 * @param device Tracked-device index
		 * @return OpenVR controller state
		 */
		vr::VRControllerState_t controller_state(const vr::TrackedDeviceIndex_t device) const;

		/** Returns the class of a tracked device.
		 * @param device Tracked-device index
		 * @return OpenVR tracked-device class
		 */
		vr::ETrackedDeviceClass device_class(const vr::TrackedDeviceIndex_t device) const;

		/** Submits a rendered eye texture to the OpenVR compositor.
		 * @param eye Eye associated with the texture
		 * @param texture_id OpenGL texture identifier
		 */
		void submit(const vr::Hmd_Eye eye, const GLuint texture_id) const;

		/** Transfers control of the OpenVR context to another thread. */
		void handoff(void) const;

		/** Updates action state and current input data. */
		void update(void) const;

		/** Queries whether an action is active, optionally applying debounce.
		 * @param action Input action to query
		 * @param debounce Whether repeated activation should be suppressed
		 * @return True when the action is active
		 */
		bool getButtonAction(const input_action_t action, const bool debounce = true) const;

		/** Returns the current position/value associated with an action.
		 * @param action Input action to query
		 * @return Action position or analog value as a vector
		 */
		glm::vec3 getButtonPosition(const input_action_t action) const;

		/** Triggers haptic feedback for the requested controller.
		 * @param action Left- or right-controller haptic action
		 */
		void haptic(const input_action_t action) const;

		/** Returns the battery charge for a tracked device.
		 * @param device Tracked-device index
		 * @return Battery charge fraction, or a negative value if unavailable
		 */
		float battery(const vr::TrackedDeviceIndex_t device) const;

		/** Reads and returns the latest application input snapshot.
		 * @return Constant reference to the current input state
		 */
		const input_state_t& read_input(void);

	private:
		const float m_clip_near;                      ///< Near clipping distance used for eye projections.
		const float m_clip_far;                       ///< Far clipping distance used for eye projections.
		input_state_t m_input_state;                  ///< Latest decoded application input state.
		std::vector<vr::TrackedDevicePose_t> m_poses; ///< Latest tracked-device poses.
		vr::VRActionSetHandle_t m_actionset;          ///< OpenVR action-set handle.
		std::map<input_action_t, vr::VRInputValueHandle_t> m_input_handle; ///< OpenVR handles indexed by action.

		vr::IVRSystem* m_system;                      ///< OpenVR system interface.
		vr::IVRInput* m_input;                        ///< OpenVR input interface.
		vr::IVRCompositor* m_compositor;              ///< OpenVR compositor interface.
		bool m_initialized;                           ///< Whether OpenVR initialization succeeded.

		/** Copy construction is disabled because the wrapper owns OpenVR state.
		 * @param other Interface whose state would otherwise be copied
		 */
		OpenVRInterface(const OpenVRInterface& other);

		/** Copy assignment is disabled because the wrapper owns OpenVR state.
		 * @param other Interface whose state would otherwise be assigned
		 * @return Copy of the supplied interface (assignment is unavailable)
		 */
		OpenVRInterface& operator=(const OpenVRInterface& other);

		/** Resolves and stores an OpenVR input action handle.
		 * @param input Application action represented by the handle
		 * @param path OpenVR action path
		 */
		void initActionHandle(const input_action_t input, const std::string& path);
};

#endif
