#pragma once

#include <time.h>
#include <glm/glm.hpp>

namespace colossus {

	// Rock data to make the physics simulation
	struct Rock {
		glm::vec2 InitialPosition = { 17.5f, 8.f };
		glm::vec2 Position = InitialPosition;       // Center of the Rock
		glm::vec2 Velocity = { 0.f, 0.f };
		float Radius = 1.0f;
		float Rotation = 0.f;                       // In radians
		float AngularVelocity = 0.f;
		glm::vec2 OnGroundNormal = { 0.f, 0.f };
		bool OnGround = false;
	};

	// Represents the top side of the quads that populate the terrain
	// Easier for the collision calculations
	struct TerrainSegment {
		glm::vec2 p0;
		glm::vec2 p1;
	};

	// Represents each piece of therrain
	// Needed by the renderer
	struct TerrainQuad {
		glm::vec2 position; // Block center
		glm::vec2 size;     
		float rotation;     // In radians
	};


	inline std::vector<TerrainSegment> generateTerrain(int count, float length) {
		std::vector<TerrainSegment> terrain;
		terrain.reserve(count * 2 + 1);

		// Semilla random
		std::srand(static_cast<unsigned>(time(nullptr)));

		glm::vec2 current(0.0f, 0.0f); // inicio en el origen

		// Guardamos los deltas para poder "reproducirlos" invertidos en Y
		std::vector<glm::vec2> deltas;
		deltas.reserve(count);

		// --- 1) Ladera izquierda: asciende ---
		for (int i = 0; i < count; ++i) {
			float angleDeg = 1.0f + (std::rand() % 45);      // [1°, 45°]
			float angleRad = glm::radians(angleDeg);

			glm::vec2 delta(length * std::cos(angleRad),
				length * std::sin(angleRad));   // dx>0, dy>0

			TerrainSegment seg;
			seg.p0 = current;
			seg.p1 = current + delta;

			terrain.push_back(seg);
			deltas.push_back(delta);
			current = seg.p1;
		}

		// --- 2) Cima: un segmento horizontal ---
		{
			TerrainSegment horiz;
			horiz.p0 = current;
			horiz.p1 = current + glm::vec2(length, 0.0f);
			terrain.push_back(horiz);
			current = horiz.p1; // avanzamos el "cursor" a la derecha de la cima
		}

		// --- 3) Ladera derecha: mismos tramos en orden inverso, pero bajando (dy negado) ---
		for (int i = count - 1; i >= 0; --i) {
			glm::vec2 delta = deltas[i];
			glm::vec2 deltaDown(delta.x, -delta.y); // mismo dx, dy invertido → baja

			TerrainSegment seg;
			seg.p0 = current;
			seg.p1 = current + deltaDown;

			terrain.push_back(seg);
			current = seg.p1;
		}

		return terrain;
	}

	inline TerrainQuad segmentToQuad(const TerrainSegment& seg, float thickness) {
		TerrainQuad quad;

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
