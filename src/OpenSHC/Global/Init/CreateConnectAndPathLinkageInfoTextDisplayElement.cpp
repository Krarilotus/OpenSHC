#include "OpenSHC/UI/DisplayElements.func.hpp"
#include "OpenSHC/DE/SHCDE/eOnScreenText.hpp"
#include "OpenSHC/UI/Enums/DisplayElementPositionModifier.hpp"

#include "OpenSHC/Globals/ConnectAndPathLinkageInfoTextDisplayElement.hpp"

// Defines the ConnectAndPathLinkageInfoTextDisplayElement instance. Its dynamic initializer (0x0059C440) is generated
// by the compiler from this definition.
OpenSHC::UI::DisplayElement OpenSHC::ConnectAndPathLinkageInfoTextDisplayElement(
        (OpenSHC::DE::SHCDE::eOnScreenText)2, 630, 9, 0,
        OpenSHC::UI::DisplayElements_Func::RenderConnectAndPathLinkageInfoTextDisplayElement::get(),
        (OpenSHC::UI::Enums::DisplayElementPositionModifier)9);

// SYNTHETIC: STRONGHOLDCRUSADER 0x0059C440
// `dynamic initializer for 'OpenSHC::ConnectAndPathLinkageInfoTextDisplayElement''
