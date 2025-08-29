#include "AudioSystem.h"

#include <Cabrankengine/Core/Logger.h>

using namespace cabrankengine;

namespace colossus {

	void AudioSystem::init() {
		s_SoundEngine = irrklang::createIrrKlangDevice();
		if (!s_SoundEngine) {
			CE_CORE_ERROR("Could not initialize the sound engine!");
		}
		else {
			CE_CORE_INFO("Sound engine initialized successfully.");
		}
		std::string_view s;
		s.data()
	}

	void AudioSystem::playSound(const std::string& path, bool looped) {
		s_SoundEngine->play2D(path.c_str(), looped);
	}
}