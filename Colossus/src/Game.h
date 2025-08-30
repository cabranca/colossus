#pragma once

#include <imgui.h>

#include <Cabrankengine/Core/Layer.h>
#include <Cabrankengine/Renderer/Texture.h>

#include "Objects.h"
#include "Player.h"

struct ImFont;

namespace colossus {

	enum class GameState { 
		Menu,    // Context for the player before the game
		Playing, // Update and render
		Paused,  // Only render
		Lost
	};

	class Game : public cabrankengine::Layer {
		public:
			Game();

			virtual void onUpdate(cabrankengine::Timestep delta) override;
			virtual void onImGuiRender() override;
			virtual void onEvent(cabrankengine::Event& event) override;

		private:
			void sInput(float delta);
			void sMovement(float delta);
			void sCollision();
			void sRender();

			void updateRockPosition(float delta);
			void updatePlayerPosition(float delta);

			void handleRockCollision(const TerrainSegment& seg);
			void handlePlayerCollision(const TerrainSegment& seg);
			void handlePlayerRockCollision();

			void pushRock(float delta);

			void renderMenu();
			void renderSettings();
			void renderArrow();

			GameState m_State = GameState::Menu; // Current game state

			Player m_Player; // Player character
			Rock m_Rock; // Sphere with physics simulation 
			std::vector<TerrainSegment> m_Terrain; // Collection of segments for the rock to roll down
			std::vector<TerrainQuad> m_TerrainRender; // Representation of the terrain segments needed by the renderer
			
			const std::string c_RockTexturePath = "assets/textures/rock.png"; // Path for the texture (relative to the binary or the project directory)
			cabrankengine::Ref<cabrankengine::Texture2D> m_RockTexture; // Loaded asset of the rock

			ImFont* m_Font;

			float m_MountainTop = 0.f;

			glm::vec2 m_Crowd1Pos = { -5.f, 0.f };
			glm::vec2 m_Crowd2Pos = { 60.f, 0.f };
			cabrankengine::Ref<cabrankengine::Texture2D> m_CrowdTexture;
			const std::string c_ScreamPath = "assets/sound/scream.mp3";
	};
}