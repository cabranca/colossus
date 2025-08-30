#include "Game.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/vector_angle.hpp>
#include <glm/trigonometric.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <Cabrankengine/Core/Application.h>
#include <Cabrankengine/Core/CollisionSolver.h>
#include <Cabrankengine/Core/Input.h>
#include <Cabrankengine/Core/Window.h>
#include <Cabrankengine/Renderer/RenderCommand.h>
#include <Cabrankengine/Renderer/Renderer2D.h>

#include "AudioSystem.h"

constexpr float PI = 3.14159265358979323846f; // Define PI constant if not available

using namespace cabrankengine;
using namespace glm;

namespace colossus {

	// In capital letters cause when this is done they must be constants (even constexpr).
	float ROCK_GRAVITY = -1.5f;
	float PLAYER_GRAVITY = -0.98 * 5;
	float MU = 1.f;

	Game::Game() {
		m_Player = Player();
		m_RockTexture = Texture2D::create(c_RockTexturePath);
		m_Terrain = generateTerrain(150, 0.2f);
		for (const auto& segment : m_Terrain) m_TerrainRender.push_back(segmentToQuad(segment, 1.f));
		m_MountainTop = m_Terrain[m_Terrain.size() / 2].p0.x;

		ImGuiIO& io = ImGui::GetIO();
		m_Font = io.Fonts->AddFontFromFileTTF("assets/fonts/OpenSans-Regular.ttf", 25.0f);

		AudioSystem::init();

		m_CrowdTexture = Texture2D::create("assets/textures/crowd.png");
	}

	void Game::onUpdate(Timestep delta) {
		if (m_State == GameState::Playing) {
			m_Player.onUpdate(delta);
			sInput(delta);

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
		sRender();
	}

	void Game::onImGuiRender() {
		if (m_State == GameState::Menu)
			renderMenu();
		else {
			renderSettings();

			if (m_Player.isPreparingPush) {
				renderArrow();
			}
		}
	}

	void Game::onEvent(Event& event) {
		m_Player.cameraController.onEvent(event);
	}

	void Game::sInput(float delta) {
		if (Input::isMouseButtonPressed(Mouse::Button0) && m_Player.isOnGround && m_Player.isInPushRange) {
			m_Player.isPreparingPush = true;
		} else if (m_Player.isPreparingPush) {
			pushRock(delta);
		}
	}

	void Game::sMovement(float dt) {
		updateRockPosition(dt);
		updatePlayerPosition(dt);
	}

	void Game::sCollision() {
		m_Player.hittingRock = false;
		m_Player.isInPushRange = false;
		m_Player.isOnGround = false;
		m_Rock.OnGround = false;

		if (m_Rock.Position.x > m_MountainTop)
			m_Player.endGame = true;

		if (m_Rock.Position.x < m_Crowd1Pos.x || m_Rock.Position.x > m_Crowd2Pos.x) {
			m_State = GameState::Lost;
			AudioSystem::playSound(c_ScreamPath, false);
		}

		for (int i = m_Terrain.size() - 1; i >= 0; i--) {
			const auto& seg = m_Terrain[i];

			if (!m_Rock.OnGround && m_Rock.Position.x + m_Rock.Radius >= seg.p0.x && m_Rock.Position.x - m_Rock.Radius <= seg.p1.x)
				handleRockCollision(seg);

			if (!m_Player.isOnGround && m_Player.position.x + m_Player.collisionSize >= seg.p0.x || m_Player.position.x - m_Player.collisionSize <= seg.p1.x)
				handlePlayerCollision(seg);
		}

		handlePlayerRockCollision();
	}	

	void Game::sRender() {

		RenderCommand::setClearColor({ 0.1f, 0.1f, 0.1f, 1 });
		RenderCommand::clear();

		//m_CameraController.onUpdate(delta);
		if (!m_Player.endGame)
			m_Player.cameraController.getCamera().setPosition({ m_Player.position, 0.f });
		else
			m_Player.cameraController.getCamera().setPosition({ m_Rock.Position, 0.f });

		Renderer2D::beginScene(m_Player.cameraController.getCamera());

		for (auto& quad : m_TerrainRender) {
			Renderer2D::drawRotatedQuad(vec3(quad.position, -0.2f), quad.size, quad.rotation, vec4(0.8f, 0.3f, 0.2f, 1.0f));
		}

		Renderer2D::drawRotatedQuad(vec3(m_Rock.Position, -0.1f), vec2(m_Rock.Radius * 2.f), m_Rock.Rotation, m_RockTexture);
		Renderer2D::drawRotatedQuad(m_Player.position, m_Player.textureSize, m_Player.rotation, m_Player.texture);
		if (m_State != GameState::Lost) {
			Renderer2D::drawQuad(vec3(m_Crowd1Pos, -0.1f), vec2(1.f), m_CrowdTexture);
			Renderer2D::drawQuad(vec3(m_Crowd2Pos, -0.1f), vec2(1.f), m_CrowdTexture);
		}

		Renderer2D::endScene();
	}

	void Game::updateRockPosition(float dt) {
		if (!m_Rock.OnGround) {
			// caída libre
			m_Rock.Velocity += glm::vec2(0.f, ROCK_GRAVITY) * dt;
		}
		else {
			// Tangente al segmento
			glm::vec2 tangent = glm::normalize(glm::vec2(-m_Rock.OnGroundNormal.y, m_Rock.OnGroundNormal.x));

			// Componente de gravedad sobre la tangente
			float g_tang = dot(vec2(0.f, ROCK_GRAVITY), tangent);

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
		m_Rock.Position.y = clamp(m_Rock.Position.y, m_Rock.Radius, FLT_MAX);

		// Actualizamos la rotación de la roca
		m_Rock.Rotation += m_Rock.AngularVelocity * dt;
	}

	void Game::updatePlayerPosition(float dt) {
		if (!m_Player.isOnGround) {
			m_Player.velocity.y += PLAYER_GRAVITY * dt; // TODO: Add player gravity factor (different from rock)
		}
		else {
			m_Player.velocity.y = m_Player.isJumping ? m_Player.jumpSpeed * dt : 0.f;
		}

		m_Player.position += m_Player.velocity * dt;
		m_Player.position.y = clamp(m_Player.position.y, m_Player.collisionSize / 2, FLT_MAX);
	}

	void Game::handleRockCollision(const TerrainSegment& seg) {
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

	void Game::handlePlayerCollision(const TerrainSegment& seg) {
		auto playerRes = CollisionSolver::collisionSphereSegment(seg.p0, seg.p1, m_Player.position, m_Player.collisionSize);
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

	void Game::handlePlayerRockCollision() {
		// Check for rock being in range for player push

		auto rockInPlayerRange = CollisionSolver::collisionSphereSphere(m_Player.position, m_Player.pushRange, m_Rock.Position, m_Rock.Radius);
		if (rockInPlayerRange.hit) {
			m_Player.isInPushRange = true;
		} else {
			return; // If player is not in push range it cannot be hitting rock
		}

		// Check for player colliding with rock
		auto playerRockCollision = CollisionSolver::collisionSphereSphere(m_Player.position, m_Player.collisionSize, m_Rock.Position, m_Rock.Radius);
		if (playerRockCollision.hit) {
			m_Player.hittingRock = true;

			// Ahora controlamos el movimiento de la roca
			// Si el player está quieto → roca se frena
			if (glm::abs(m_Player.velocity.x) < 0.001f) {
				m_Rock.Velocity.x = 0.f;
			}
			else {
				// Si el player se mueve → roca adopta la velocidad del player
				// Podés interpolar para no hacerlo tan brusco
				m_Rock.Velocity.x = m_Player.velocity.x;
			}

			// Opcional: frenamos velocidad vertical si la colisión es más lateral
			float vn = dot(m_Rock.Velocity, playerRockCollision.normal);
			if (vn < 0.f)
				m_Rock.Velocity -= vn * playerRockCollision.normal;

			if (!m_Rock.OnGround)
				m_Rock.AngularVelocity = 0.f;
		}
	}

	void Game::pushRock(float delta) {
		auto& window = Application::get().getWindow();
		float windowWidth = (float)window.getWidth();
		float windowHeight = (float)window.getHeight();

		const vec2 mouseCoords(Input::getMouseX() - windowWidth / 2.f, Input::getMouseY() - windowHeight / 2.f);

		const float angle = clamp(glm::orientedAngle(vec2(1.f,0.f), mouseCoords), 0.f, PI / 2.f);
		
		// Add velocity to rock using angle relative to mouse
		const auto impulse = vec2(1.f, 1.f) * mat2(cos(angle), sin(angle), -sin(angle), cos(angle)) * m_Player.pushForce;

		m_Rock.Velocity = impulse * delta;

		m_Player.isPreparingPush = false;
	}

	void Game::renderMenu() {
		std::string storyText = R"(
				Tu pueblo ha sufrido por mil años la tarea de empujar al COLOSO, una roca monumental que desciende por la montaña hacia el pueblo.
				Hoy cumpliste la mayoría de edad por lo que es tu turno de empezar esta tarea titánica y defender a tu gente.
				Serás capaz de llegar a la CIMA?
			)";

		// Idealmente esto se setearía en el constructor y se actualizaría con el evento de onWindowResize.
		auto& window = Application::get().getWindow();
		float windowWidth = (float)window.getWidth();
		float windowHeight = (float)window.getHeight();

		// Obtener el offset correcto de la ventana principal
		ImGuiViewport* viewport = ImGui::GetMainViewport();

		// Crear ventana invisible para centrar elementos
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(ImVec2(windowWidth, windowHeight));
		ImGui::Begin("Menu", nullptr,
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoMove);

		// Ajustar wrapping al 60% del ancho de la ventana
		float textWidth = windowWidth * 0.6f;
		ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + textWidth);

		// Calcular tamaño del texto para centrarlo
		ImVec2 textSize = ImGui::CalcTextSize(storyText.c_str(), nullptr, false, textWidth);
		ImGui::SetCursorPosX((windowWidth - textSize.x) * 0.5f); // centrado horizontal
		ImGui::PushFont(m_Font);
		ImGui::TextWrapped("%s", storyText.c_str());
		ImGui::PopFont();

		ImGui::PopTextWrapPos();

		ImGui::Dummy(ImVec2(0.0f, 40.0f)); // separación vertical

		// Botón centrado
		ImVec2 buttonSize(120, 40);
		ImGui::SetCursorPosX((windowWidth - buttonSize.x) * 0.5f);
		if (ImGui::Button("Jugar", buttonSize)) {
			m_State = GameState::Playing;
			AudioSystem::playSound("assets/sound/mountains.mp3", true);
		}

		ImGui::End();
	}

#ifdef CE_DEBUG
	void Game::renderSettings() {
		ImGui::Begin("Settings");

		ImGui::InputFloat2("Rock Initial Position", glm::value_ptr(m_Rock.InitialPosition));
		ImGui::InputFloat("Rock Radius", &m_Rock.Radius);
		ImGui::InputFloat("Rock Gravity", &ROCK_GRAVITY);
		ImGui::InputFloat("MU", &MU);
		ImGui::InputFloat2("Player Initial Position", glm::value_ptr(m_Player.initialPosition));
		ImGui::InputFloat("Player Strength", &m_Player.pushForce);
		ImGui::InputFloat("Player Speed", &m_Player.speed);
		ImGui::InputFloat("Player Jump Speed", &m_Player.jumpSpeed);
		ImGui::InputFloat("Player Gravity", &PLAYER_GRAVITY);

		int stateIndex = static_cast<int>(m_State);

		ImGui::RadioButton("Playing", &stateIndex, 1);
		ImGui::RadioButton("Paused", &stateIndex, 2);

		m_State = static_cast<GameState>(stateIndex);

		if (ImGui::Button("Reset Player")) {
			m_Player.position = m_Player.initialPosition;
			m_Player.velocity = vec2(0.f);
			m_Player.isOnGround = false;
			m_State = GameState::Playing;
		}

		if (ImGui::Button("Reset Rock")) {
			m_Rock.Position = m_Rock.InitialPosition;
			m_Rock.Velocity = vec2(0.f);
			m_Rock.AngularVelocity = 0.f;
			m_Rock.Rotation = 0.f;
			m_Rock.OnGround = false;
			m_Rock.OnGroundNormal = vec2(0.f);
			m_State = GameState::Playing;
		}

		ImGui::End();
	}
#else
	void Game::renderSettings() {
		ImGui::Begin("Settings");

		if (ImGui::Button("Reset Player")) {
			m_Player.position = m_Player.initialPosition;
			m_Player.velocity = vec2(0.f);
			m_Player.isOnGround = false;
			m_State = GameState::Playing;
		}

		if (ImGui::Button("Reset Rock")) {
			m_Rock.Position = m_Rock.InitialPosition;
			m_Rock.Velocity = vec2(0.f);
			m_Rock.AngularVelocity = 0.f;
			m_Rock.Rotation = 0.f;
			m_Rock.OnGround = false;
			m_Rock.OnGroundNormal = vec2(0.f);
			m_State = GameState::Playing;
		}

		ImGui::End();
	}
#endif

	void Game::renderArrow() {
		auto& window = Application::get().getWindow();
		float windowWidth = (float)window.getWidth();
		float windowHeight = (float)window.getHeight();

		auto [mouseX, mouseY] = Input::getMousePosition();

		ImDrawList* drawList = ImGui::GetForegroundDrawList();

		ImVec2 start(windowWidth / 2.f, windowHeight / 2.f);
		ImVec2 end(mouseX, mouseY);

		// --- Calcular dirección ---
		ImVec2 dir = ImVec2(end.x - start.x, end.y - start.y);
		float len = sqrtf(dir.x * dir.x + dir.y * dir.y);

		if (len > 0.0001f) {
			// normalizar
			dir.x /= len;
			dir.y /= len;

			// ángulo en radianes respecto al eje X positivo (antihorario)
			float angle = atan2f(dir.y, dir.x);

			// rango en radianes: [0°, 45°] antihorario
			float maxAngle = 0.0f;
			float minAngle = -45.0f * (3.14159265f / 180.0f);

			if (angle < minAngle) angle = minAngle;
			if (angle > maxAngle) angle = maxAngle;

			// reconstruir dirección clamped
			dir.x = cosf(angle);
			dir.y = sinf(angle);

			// recalcular end usando la misma longitud
			end.x = start.x + dir.x * len;
			end.y = start.y + dir.y * len;
		}

		// Dibuja la línea base
		drawList->AddLine(start, end, IM_COL32(255, 0, 0, 255), 2.0f);

		// --- Dibujar punta de flecha ---
		float arrowSize = 12.0f;

		// dirección perpendicular (para darle ancho a la punta)
		ImVec2 perp(-dir.y, dir.x);

		ImVec2 p1 = end;
		ImVec2 p2 = ImVec2(end.x - dir.x * arrowSize + perp.x * (arrowSize * 0.5f),
			end.y - dir.y * arrowSize + perp.y * (arrowSize * 0.5f));
		ImVec2 p3 = ImVec2(end.x - dir.x * arrowSize - perp.x * (arrowSize * 0.5f),
			end.y - dir.y * arrowSize - perp.y * (arrowSize * 0.5f));

		// triángulo de la punta
		drawList->AddTriangleFilled(p1, p2, p3, IM_COL32(255, 0, 0, 255));
	}
}
