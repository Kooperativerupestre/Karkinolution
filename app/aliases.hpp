#pragma once


#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/synchronized_environment.hpp"
#include "karkinolution/networking/client_side/world/world.hpp"
#include "karkinolution/networking/client_side/world/worlds_storage.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/label.hpp"
#include "opsiamethystos/graphics/panel/components/storage.hpp"
#include "opsiamethystos/graphics/panel/panel.hpp"

#include <opsiamethystos/graphics/panel/components/low_level/button.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/text_input.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>

namespace KApp {

	using World    = Karkinolution::Networking::ClientSide::World::World;
	namespace Math = Opsiamethystos::Math;

	using Button = Opsiamethystos::Graphics::Panel::Components::LowLevel::Button::RectangleButton;
	using Opsiamethystos::Graphics::Panel::Components::LowLevel::Button::ButtonStyles;
	using Label     = Opsiamethystos::Graphics::Panel::Components::LowLevel::RectangleLabel;
	using TextInput = Opsiamethystos::Graphics::Panel::Components::LowLevel::TextInput;
	using Component = Opsiamethystos::Graphics::Panel::Components::Component;
	using Opsiamethystos::Graphics::Panel::Panel;
	using Opsiamethystos::Graphics::Panel::Components::ComponentsStorage;
	using WorldResponseResult = Karkinolution::Networking::ClientSide::Client::WorldResponseResult;
	using WorldRequestData    = Karkinolution::Networking::ClientSide::Client::WorldRequestData;
	using Karkinolution::Networking::ClientSide::SynchronizedEnvironment;
} // namespace KApp
