#include "AudioSystem.h"

#include <Cabrankengine/Core/Logger.h>

using namespace cabrankengine;

namespace colossus {

	void AudioSystem::init() {
		s_SoundEngine = irrklang::createIrrKlangDevice();
		s_SoundEngine->setSoundVolume(0.5f);
		if (!s_SoundEngine) {
			CE_CORE_ERROR("Could not initialize the sound engine!");
		}
		else {
			CE_CORE_INFO("Sound engine initialized successfully.");
		}
	}

	void AudioSystem::playSound(const std::string& path, bool looped) {
		if (!s_SoundEngine->isCurrentlyPlaying(path.c_str()))
			s_SoundEngine->play2D(path.c_str(), looped);
	}
}