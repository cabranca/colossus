#include <Cabrankengine.h>

#include <Cabrankengine/Core/EntryPoint.h>
#include <Cabrankengine/Core/Window.h>

#include "Game.h"

namespace colossus {

	class Colossus : public cabrankengine::Application {
		public:
			Colossus() {
				pushLayer(new Game());
				getWindow().setVSync(false);
			}
	};

}

cabrankengine::Application* cabrankengine::createApplication() {
	return new colossus::Colossus();
}