#include <Cabrankengine/Renderer/OrthographicCameraController.h>
#include <Cabrankengine/Renderer/Texture.h>

namespace colossus {
    class Player {
        public:
            Player();

            void onUpdate(cabrankengine::Timestep delta);

            glm::vec2 initialPosition = { 0.f, 0.f };
		    glm::vec2 position = initialPosition;
            float rotation = 0.f;
            glm::vec2 velocity = {0.f, 0.f};
            float speed = 300.0f; // Modifier for the velocity
            float jumpSpeed = 1000.0f;
            float pushForce = 100.0f;
            float collisionSize = 0.25f;
            float pushRange = 0.3f;
            glm::vec2 onGroundNormal = {0.f, 0.f};
            bool isOnGround = false;
            bool isJumping = false;
            bool isPreparingPush = false;
            bool hittingRock = false;
            bool isInPushRange = false;
            bool endGame = false;

            glm::vec2 textureSize = {0.5f, 0.5f};
            cabrankengine::Ref<cabrankengine::Texture2D> texture;

			cabrankengine::OrthographicCameraController cameraController; // Can zoom in and out with the mouse wheel
    };
}
