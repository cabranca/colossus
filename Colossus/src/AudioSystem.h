#pragma once

#include <Cabrankengine/Core/Core.h>
#include <irrKlang.h>
#include <string>

namespace colossus {

	class AudioSystem {
	public:
		static void init();

		static void playSound(const std::string& path, bool looped);

	private:
		inline static irrklang::ISoundEngine* s_SoundEngine = nullptr;
	};
}