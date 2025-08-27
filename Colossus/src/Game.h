#pragma once

#include <Cabrankengine/Core/Layer.h>
#include <Cabrankengine/Renderer/OrthographicCameraController.h>
#include <Cabrankengine/Renderer/Texture.h>

namespace colossus {

	enum class GameState { Playing, Paused };

	struct Sphere {
		glm::vec2 InitialPosition = { 17.5f, 8.f };
		glm::vec2 Position = InitialPosition;
		glm::vec2 Velocity = { 0.f, 0.f };
		float Radius = 0.1f;
		float Rotation = 0.f;
		float AngularVelocity = 0.f;
		glm::vec2 OnGroundNormal = { 0.f, 0.f };
		bool OnGround = false;
	};

	struct Quad {
		glm::vec2 position; // centro
		glm::vec2 size;     // (largo, grosor)
		float rotation;     // en radianes
	};

	struct Segment {
		glm::vec2 p0;
		glm::vec2 p1;
	};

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

			cabrankengine::OrthographicCameraController m_CameraController;
			const std::string c_SphereTexturePath = "assets/textures/awesomeface.png";
			cabrankengine::Ref<cabrankengine::Texture2D> m_SphereTexture;

			Sphere m_Sphere;
			std::vector<Quad> m_TerrainRender;
			std::vector<Segment> m_Terrain;

			GameState m_State = GameState::Playing;
	};

	inline std::vector<Segment> generateTerrain(int count, float length) {
		std::vector<Segment> terrain;
		terrain.reserve(count);

		// Semilla random
		std::srand(static_cast<unsigned>(std::time(nullptr)));

		glm::vec2 current(0.0f, 0.0f); // inicio en el origen

		for (int i = 0; i < count; i++) {
			// ángulo random entre 1° y 45°
			float angleDeg = 1.0f + (std::rand() % 45);
			float angleRad = glm::radians(angleDeg);

			// desplazamiento
			glm::vec2 delta(length * std::cos(angleRad),
				length * std::sin(angleRad));

			Segment seg;
			seg.p0 = current;
			seg.p1 = current + delta;

			terrain.push_back(seg);

			// avanzar
			current = seg.p1;
		}

		return terrain;
	}

	inline Quad segmentToQuad(const Segment& seg, float thickness) {
		Quad quad;

		glm::vec2 AB = seg.p1 - seg.p0;
		float length = glm::length(AB);

		// Ángulo del segmento
		quad.rotation = std::atan2(AB.y, AB.x);

		// Centro del segmento
		glm::vec2 mid = (seg.p1 + seg.p0) * 0.5f;

		// Normal hacia abajo (perpendicular a AB)
		glm::vec2 n = glm::normalize(glm::vec2(-AB.y, AB.x));

		// Si Y+ es hacia arriba, usamos -n para ir hacia abajo
		quad.position = mid - n * (thickness * 0.5f);

		// Ancho = largo del segmento, Alto = thickness
		quad.size = glm::vec2(length, thickness);

		return quad;
	}
}