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

	Game::Game() {
		m_Player = Player();
		m_RockTexture = Texture2D::create(c_RockTexturePath);
		m_Terrain = generateTerrain(100, 0.2f);
		for (const auto& segment : m_Terrain) m_TerrainRender.push_back(segmentToQuad(segment, 1.f));
	}

	void Game::onUpdate(Timestep delta) {
		if (m_State == GameState::Playing) {
			//sInput();
			m_Player.onUpdate(delta);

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
		ImGui::InputFloat("Player Speed", &m_Player.speed);
		ImGui::InputFloat("Player Jump Speed", &m_Player.jumpSpeed);

		int stateIndex = static_cast<int>(m_State);

		ImGui::RadioButton("Playing", &stateIndex, 0);
		ImGui::RadioButton("Paused", &stateIndex, 1);

		m_State = static_cast<GameState>(stateIndex);

		if (ImGui::Button("Reset Player")) {
			m_Player.position = m_Player.initialPosition;
			m_Player.velocity = vec2(0.f);
			m_Player.isOnGround = false;
		}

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
		m_Player.cameraController.onEvent(event);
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

		// Actualizamos posición de la roca
		m_Rock.Position += m_Rock.Velocity * dt;

		// Actualizamos la rotación de la roca
		m_Rock.Rotation += m_Rock.AngularVelocity * dt;

		if (!m_Player.isOnGround) {
			m_Player.velocity.y += GRAVITY * 5 * dt; // TODO: Add player gravity factor (different from rock)
		} else {
			m_Player.velocity.y = m_Player.isJumping ? m_Player.jumpSpeed * dt : 0.f;
		}

		m_Player.position += m_Player.velocity * dt;
	}

	void Game::sCollision() {
		m_Player.isOnGround = false;
		m_Rock.OnGround = false;

		for (int i = m_Terrain.size() - 1; i >= 0; i--) {
			const auto& seg = m_Terrain[i];

			if (!m_Rock.OnGround && m_Rock.Position.x + m_Rock.Radius >= seg.p0.x && m_Rock.Position.x - m_Rock.Radius <= seg.p1.x) {
				auto res = CollisionSolver::collisionSphereSegment(seg.p0, seg.p1, m_Rock.Position, m_Rock.Radius);
				if (res.hit) {
					m_Rock.OnGround = true;
					m_Rock.Position += res.normal * res.penetration;
					m_Rock.OnGroundNormal = res.normal; // <--- guardar normal

					float vn = dot(m_Rock.Velocity, res.normal);
					if (vn < 0.f)
						m_Rock.Velocity -= vn * res.normal;
				}
			}

			if (!m_Player.isOnGround && m_Player.position.x + m_Player.collisionSize.x >= seg.p0.x || m_Player.position.x - m_Player.collisionSize.x <= seg.p1.x) {
				auto playerRes = CollisionSolver::collisionSphereSegment(seg.p0, seg.p1, m_Player.position, m_Player.collisionSize.y);
				if (playerRes.hit) {
					m_Player.isOnGround = true;
					m_Player.isJumping = false;
					m_Player.position += playerRes.normal * playerRes.penetration;
					m_Player.onGroundNormal = playerRes.normal;

					float vn = dot(m_Player.velocity, playerRes.normal);
					if (vn < 0.f)
						m_Player.velocity -= vn * playerRes.normal;
				}
			}
		}
	}	

	void Game::sRender(Timestep delta) {

		RenderCommand::setClearColor({ 0.1f, 0.1f, 0.1f, 1 });
		RenderCommand::clear();

		//m_CameraController.onUpdate(delta);
		m_Player.cameraController.getCamera().setPosition({ m_Player.position, 0.f });

		Renderer2D::beginScene(m_Player.cameraController.getCamera());

		for (auto& quad : m_TerrainRender) {
			Renderer2D::drawRotatedQuad(vec3(quad.position, -0.1f), quad.size, quad.rotation, vec4(0.8f, 0.3f, 0.2f, 1.0f));
		}

		Renderer2D::drawRotatedQuad(m_Rock.Position, vec2(m_Rock.Radius * 2.f), m_Rock.Rotation, m_RockTexture);
		Renderer2D::drawRotatedQuad(m_Player.position, m_Player.textureSize, m_Player.rotation, m_Player.texture);

		Renderer2D::endScene();
	}

}
