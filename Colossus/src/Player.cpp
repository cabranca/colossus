#include "Player.h"

#include <Cabrankengine/Core/Input.h>

using namespace cabrankengine;

namespace colossus {
    Player::Player() : cameraController(1280.0f / 720.0f, true) {
        texture = Texture2D::create("assets/textures/player.png");
    }

    void Player::onUpdate(Timestep delta) {
        velocity.x = 0.f;
        if (endGame) return;

        if (isPreparingPush) return;

        if (Input::isKeyPressed(Key::A)) {
            velocity.x -= speed * delta;
        } else if (!hittingRock && Input::isKeyPressed(Key::D)) {
            velocity.x += speed * delta;
        }

        if (!hittingRock && !isJumping) {
            if (Input::isKeyPressed(Key::Space)) {
                isJumping = true;
            }
        }
    }
}
