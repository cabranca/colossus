#include "Game.h"

#include <imgui.h>

#include <Cabrankengine/Core/CollisionSolver.h>
#include <Cabrankengine/Renderer/RenderCommand.h>
#include <Cabrankengine/Renderer/Renderer2D.h>

using namespace cabrankengine;
using namespace glm;

namespace colossus {

	float GRAVITY = -0.98f;
	float MU = 1.f;

	Game::Game() : m_CameraController(1280.0f / 720.0f, true) {
		m_RockTexture = Texture2D::create(c_RockTexturePath);
		m_Terrain = generateTerrain(100, 0.2f);
		for (const auto& segment : m_Terrain) m_TerrainRender.push_back(segmentToQuad(segment, 1.f));
	}

	void Game::onUpdate(Timestep delta) {
		if (m_State == GameState::Playing) {
			sInput();

			// --- Física con substeps ---
			const float fixedDT = 1.0f / 120.0f; // 120 FPS de física
			float remaining = static_cast<float>(delta);

			while (remaining > 0.0f) {
				float dt = std::min(fixedDT, remaining);
				sMovement(dt);
				sCollision();
				remaining -= dt;
			}

			
		}
		sRender(delta);
	}

	void Game::onImGuiRender() {
#ifdef CE_DEBUG
		ImGui::Begin("Settings");

		ImGui::InputFloat("Rock Radius", &m_Rock.Radius);
		ImGui::InputFloat("Gravity", &GRAVITY);
		ImGui::InputFloat("MU", &MU);

		int stateIndex = static_cast<int>(m_State);

		ImGui::RadioButton("Playing", &stateIndex, 0);
		ImGui::RadioButton("Paused", &stateIndex, 1);

		m_State = static_cast<GameState>(stateIndex);

		if (ImGui::Button("Reset Rock")) {
			m_Rock.Position = m_Rock.InitialPosition;
			m_Rock.Velocity = vec2(0.f);
			m_Rock.AngularVelocity = 0.f;
			m_Rock.Rotation = 0.f;
			m_Rock.OnGround = false;
			m_Rock.OnGroundNormal = vec2(0.f);
		}

		ImGui::End();
#endif
	}

	void Game::onEvent(Event& event) {
		m_CameraController.onEvent(event);
	}

	void Game::sInput() {
	}

	void Game::sMovement(Timestep delta) {
		float dt = static_cast<float>(delta);

		if (!m_Rock.OnGround) {
			// caída libre
			m_Rock.Velocity += glm::vec2(0.f, GRAVITY) * dt;
		}
		else {
			// Tangente al segmento
			glm::vec2 tangent = glm::normalize(glm::vec2(-m_Rock.OnGroundNormal.y, m_Rock.OnGroundNormal.x));

			// Componente de gravedad sobre la tangente
			float g_tang = dot(vec2(0.f, GRAVITY), tangent);

			// Aceleración tangencial considerando rodamiento (esfera sólida)
			float a_tang = MU * (5.0f / 7.0f) * g_tang;

			// Actualizamos velocidad tangencial
			m_Rock.Velocity += tangent * a_tang * dt;

			// Actualizamos rotación según desplazamiento tangencial
			float tangentialSpeed = dot(m_Rock.Velocity, tangent);
			m_Rock.AngularVelocity = tangentialSpeed / m_Rock.Radius;
		}

		// Actualizamos posición
		m_Rock.Position += m_Rock.Velocity * dt;

		// Actualizamos la rotación
		m_Rock.Rotation += m_Rock.AngularVelocity * dt;
	}

	void Game::sCollision() {
		m_Rock.OnGround = false;

		for (int i = m_Terrain.size() - 1; i >= 0; i--) {
			const auto& seg = m_Terrain[i];

			if (m_Rock.Position.x + m_Rock.Radius < seg.p0.x || m_Rock.Position.x - m_Rock.Radius > seg.p1.x)
				continue;

			auto res = CollisionSolver::collisionSphereSegment(seg.p0, seg.p1, m_Rock.Position, m_Rock.Radius);
			if (res.hit) {
				m_Rock.OnGround = true;
				m_Rock.Position += res.normal * res.penetration;
				m_Rock.OnGroundNormal = res.normal; // <--- guardar normal

				float vn = dot(m_Rock.Velocity, res.normal);
				if (vn < 0.f)
					m_Rock.Velocity -= vn * res.normal;
				break;
			}
		}
	}

	

	void Game::sRender(Timestep delta) {

		RenderCommand::setClearColor({ 0.1f, 0.1f, 0.1f, 1 });
		RenderCommand::clear();

		//m_CameraController.onUpdate(delta);
		m_CameraController.getCamera().setPosition({ m_Rock.Position, 0.f });

		Renderer2D::beginScene(m_CameraController.getCamera());

		for (auto& quad : m_TerrainRender) {
			Renderer2D::drawRotatedQuad(vec3(quad.position, -0.1f), quad.size, quad.rotation, vec4(0.8f, 0.3f, 0.2f, 1.0f));
		}

		Renderer2D::drawRotatedQuad(m_Rock.Position, vec2(m_Rock.Radius * 2.f), m_Rock.Rotation, m_RockTexture);

		Renderer2D::endScene();
	}

}
