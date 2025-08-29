#pragma once

#include <Cabrankengine/Core/Core.h>
#include <irrKlang.h>
#include <Cabrankengine/ECS/Components.hpp>

namespace colossus {

	class AudioSystem {
	public:
		static void init();

		static void playSound(const cabrankengine::CAudio2D& cAudio2D);

	private:
		inline static irrklang::ISoundEngine* s_SoundEngine = nullptr;
	};
}