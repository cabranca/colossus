#include "Game.h"

#include <Cabrankengine/Renderer/RenderCommand.h>
#include <Cabrankengine/Renderer/Renderer2D.h>
#include <Cabrankengine/Core/CollsiionSolver.h>

using namespace cabrankengine;
using namespace glm;

namespace colossus {

	constexpr float GRAVITY = -0.98f;

	Game::Game() : m_CameraController(1280.0f / 720.0f, true) {
		m_SphereTexture = Texture2D::create(c_SphereTexturePath);
		m_Terrain = generateTerrain(100, 0.2f);
		for (const auto& segment : m_Terrain) m_TerrainRender.push_back(segmentToQuad(segment, 1.f));
	}

	void Game::onUpdate(Timestep delta) {
		sInput();
		sMovement(delta);
		sCollision();
		sRender(delta);
	}

	void Game::onImGuiRender() {

	}

	void Game::onEvent(Event& event) {
		m_CameraController.onEvent(event);
	}

	void Game::sInput() {
	}

	void Game::sCollision() {
		for (int i = m_Terrain.size() - 1; i >= 0; i--) {
			if (m_Sphere.Position.x + m_Sphere.Radius < m_Terrain[i].p0.x || m_Sphere.Position.x - m_Sphere.Radius > m_Terrain[i].p1.x)
				continue;

			auto res = CollisionSolver::collisionSphereSegment(m_Terrain[i].p0, m_Terrain[i].p1, m_Sphere.Position, m_Sphere.Radius);
			if (res.hit) {
				m_Sphere.OnGround = true;
				m_Sphere.Position += res.normal * res.penetration;
				m_Sphere.OnGroundNormal = res.normal; // <--- guardar normal
				break;
			}
		}
	}

	void Game::sMovement(Timestep delta) {
		float dt = static_cast<float>(delta);

		if (!m_Sphere.OnGround) {
			// caída libre
			m_Sphere.Velocity += glm::vec2(0.f, GRAVITY) * dt;
		}
		else {
			glm::vec2 tangent = glm::normalize(glm::vec2(-m_Sphere.OnGroundNormal.y, m_Sphere.OnGroundNormal.x));
			float a_tang = glm::dot(glm::vec2(0.f, GRAVITY), tangent);
			m_Sphere.Velocity += tangent * a_tang * dt;
		}

		m_Sphere.Position += m_Sphere.Velocity * dt;
	}

	void Game::sRender(Timestep delta) {

		RenderCommand::setClearColor({ 0.1f, 0.1f, 0.1f, 1 });
		RenderCommand::clear();

		//m_CameraController.onUpdate(delta);
		m_CameraController.getCamera().setPosition({ m_Sphere.Position, 0.f });

		Renderer2D::beginScene(m_CameraController.getCamera());

		for (auto& quad : m_TerrainRender) {
			Renderer2D::drawRotatedQuad(vec3(quad.position, -0.1f), quad.size, quad.rotation, vec4(0.8f, 0.3f, 0.2f, 1.0f));
		}

		Renderer2D::drawRotatedQuad(m_Sphere.Position, vec2(m_Sphere.Radius * 2.f), 0.f, m_SphereTexture);

		Renderer2D::endScene();
	}

}
