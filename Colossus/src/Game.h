#pragma once

#include <Cabrankengine/Core/Layer.h>
#include <Cabrankengine/Renderer/OrthographicCameraController.h>
#include <Cabrankengine/Renderer/Texture.h>

#include "Objects.h"

namespace colossus {

	enum class GameState { Playing, Paused }; // Playing: update and render; Paused: only render

	class Game : public cabrankengine::Layer {
		public:
			Game();

			virtual void onUpdate(cabrankengine::Timestep delta) override;
			virtual void onImGuiRender() override;
			virtual void onEvent(cabrankengine::Event& event) override;

		private:
			void sInput();
			void sMovement(cabrankengine::Timestep delta);
			void sCollision();
			void sRender(cabrankengine::Timestep delta);

			GameState m_State = GameState::Playing; // Current game state

			Rock m_Rock; // Sphere with physics simulation 
			std::vector<TerrainSegment> m_Terrain; // Collection of segments for the rock to roll down
			std::vector<TerrainQuad> m_TerrainRender; // Representation of the terrain segments needed by the renderer
			

			cabrankengine::OrthographicCameraController m_CameraController; // Can zoom in and out with the mouse wheel
			const std::string c_RockTexturePath = "assets/textures/awesomeface.png"; // Path for the texture (relative to the binary or the project directory)
			cabrankengine::Ref<cabrankengine::Texture2D> m_RockTexture; // Loaded asset of the rock
	};
}