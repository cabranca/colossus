#include "CollsiionSolver.h"

using namespace glm;

namespace cabrankengine {

    CollisionResult CollisionSolver::collisionSphereOBB(const vec2& sphereCenter, float sphereRadius, const vec2& boxCenter, const vec2& boxHalfSize, float boxRotation) {
        
        CollisionResult result{ false, {0,0}, 0 };

        // 1) Matriz de rotación (box->mundo)
        float c = cos(boxRotation);
        float s = sin(boxRotation);

        mat2 rot = mat2(c, s, -s, c);

        // 2) Pasar esfera al espacio local de la caja
        mat2 rotT = transpose(rot); // inversa de rot
        vec2 boxToSphere = sphereCenter - boxCenter;
        vec2 localCenter = rotT * boxToSphere;

        // 3) Clampear el centro de la esfera a los límites del box local
        vec2 closest = clamp(localCenter, -boxHalfSize, boxHalfSize);

        // 4) Vector desde punto más cercano en caja hasta centro de esfera
        vec2 diff = localCenter - closest;
        float dist2 = dot(diff, diff);

        // 5) Si dentro del radio => hay colisión
        float radius = sphereRadius;
        if (dist2 <= radius * radius) {
            result.hit = true;

            float dist = sqrt(dist2);
            if (dist > 0.0001f) {
                vec2 localNormal = diff / dist;  // normal en espacio local
                result.normal = rot * localNormal;    // rotar de nuevo a mundo
                result.penetration = radius - dist;
            }
            else {
                // Caso raro: centro esfera está dentro del box
                result.normal = vec2(0, 1);
                result.penetration = radius;
            }
        }

        return result;
	}

    CollisionResult CollisionSolver::collisionSphereSegment(const vec2& p0, const vec2& p1, const vec2& sphereCenter, float radius) {
        CollisionResult result{ false, {0,0}, 0 };

        vec2 AB = p1 - p0;
        vec2 AC = sphereCenter - p0;

        float ab2 = dot(AB, AB);
        float t = dot(AC, AB) / ab2;

        // clamp t dentro del segmento
        t = clamp(t, 0.0f, 1.0f);

        // punto más cercano en el segmento
        vec2 P = p0 + t * AB;

        // distancia al círculo
        vec2 diff = sphereCenter - P;
        float dist2 = dot(diff, diff);

        // 5) Si dentro del radio => hay colisión
        if (dist2 <= radius * radius) {
            result.hit = true;

            float dist = sqrt(dist2);
            if (dist > 0.0001f) {
                result.normal = diff / dist;
                result.penetration = radius - dist;
            }
            else {
                // Caso raro: centro esfera está dentro del box
                result.normal = vec2(0, 1);
                result.penetration = radius;
            }
        }

        return result;
    }
}
