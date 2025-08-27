#pragma once

#include <glm/glm.hpp>

namespace cabrankengine {

	struct CollisionResult {
		bool hit;
		glm::vec2 normal;  // dirección de corrección (de caja hacia esfera)
		float penetration; // cuánto se superponen
	};

	class CollisionSolver {
		public:

			static CollisionResult collisionSphereOBB(const glm::vec2& sphereCenter, float sphereRadius, const glm::vec2& boxCenter, const glm::vec2& boxHalfSize, float boxRotation);
			static CollisionResult collisionSphereSegment(const glm::vec2& p0, const glm::vec2& p1, const glm::vec2& sphereCenter, float radius);
			static CollisionResult collisionSphereSphere(const glm::vec2& s1, float r1, const glm::vec2& s2, float r2);
	};
}