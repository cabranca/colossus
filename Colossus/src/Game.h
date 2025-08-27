#pragma once

#include <Cabrankengine/Core/Layer.h>
#include <Cabrankengine/Renderer/Texture.h>

#include "Objects.h"
#include "Player.h"

namespace colossus {

	enum class GameState { Playing, Paused }; // Playing: update and render; Paused: only render

	class Game : public cabrankengine::Layer {
		public:
			Game();

			virtual void onUpdate(cabrankengine::Timestep delta) override;
			virtual void onImGuiRender() override;
			virtual void onEvent(cabrankengine::Event& event) override;

		private:
			void sMovement(float delta);
			void sCollision();
			void sRender();

			void updateRockPosition(float delta);
			void updatePlayerPosition(float delta);

			void handleRockCollision(const TerrainSegment& seg);
			void handlePlayerCollision(const TerrainSegment& seg);
			void handlePlayerRockCollision();

			GameState m_State = GameState::Playing; // Current game state

			Player m_Player; // Player character
			Rock m_Rock; // Sphere with physics simulation 
			std::vector<TerrainSegment> m_Terrain; // Collection of segments for the rock to roll down
			std::vector<TerrainQuad> m_TerrainRender; // Representation of the terrain segments needed by the renderer
			
			const std::string c_RockTexturePath = "assets/textures/rock.png"; // Path for the texture (relative to the binary or the project directory)
			cabrankengine::Ref<cabrankengine::Texture2D> m_RockTexture; // Loaded asset of the rock
	};
}