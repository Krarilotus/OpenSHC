#include "../TextureRenderCore.func.hpp"

#include "OpenSHC/UI/Rendering/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Rendering/TextureRenderCore.func.hpp"
#include "OpenSHC/IO/Graphics/GmID.hpp"
#include "OpenSHC/Text/FontRenderType.hpp"

#include "OpenSHC/Globals/COL_WHITE.hpp"
#include "OpenSHC/Globals/DAT_GMImageHeaders.hpp"
#include "OpenSHC/Globals/DAT_GMImageOffsets.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/GMFirstPictureIndex.hpp"
#include "OpenSHC/Globals/PTR_ARRAY_Unknown_UnitGMHeights.hpp"

namespace OpenSHC {
namespace UI {
    namespace Rendering {

        using IO::Graphics::GmID;
        using Text::FontRenderType;

        // FUNCTION: STRONGHOLDCRUSADER 0x00455540
        void TextureRenderCore::renderTextChar(int xPos, int yPos, int imageId, FontRenderType renderType,
            int lineHeight, ushort fillColor, int blendStrength)
        {
            ushort* const imageSource
                = (ushort*)(DAT_GMImageOffsets::instance[imageId] + (int)this->gmProcessedImageData);
            this->mbr_0x6c = 0;
            if (DAT_TextManagerObject::instance.field_0x24 || DAT_TextManagerObject::instance.field_0x28) {
                int shadowOffset = 0;
                if (DAT_TextManagerObject::instance.drawingTextShadow) {
                    shadowOffset = 2;
                }
                int iconPicture = 0;
                int iconY;
                if (lineHeight == 27) {
                    iconPicture = 19;
                    iconY = 3;
                } else if (lineHeight == 20) {
                    iconPicture = 20;
                    iconY = 2;
                }
                if (iconPicture != 0) {
                    int const iconWidth
                        = DAT_GMImageHeaders::instance
                              .imh[GMFirstPictureIndex::instance[IO::Graphics::GID_INTERFACE_ICONS_3] + iconPicture - 1]
                              .width;
                    int const charWidth = DAT_GMImageHeaders::instance.imh[imageId].width;
                    int const iconX = xPos;
                    xPos += (iconWidth - charWidth) / 2 + shadowOffset;
                    if (DAT_TextManagerObject::instance.field_0x24 && blendStrength != 32) {
                        MACRO_CALL_MEMBER(TextureRenderCore_Func::renderGMWithBlending,
                            DAT_TextureRenderCoreObject::ptr)(IO::Graphics::GID_INTERFACE_ICONS_3, iconPicture, iconX,
                            iconY - lineHeight + yPos, blendStrength);
                    }
                    this->mbr_0x6c = iconWidth - DAT_GMImageHeaders::instance.imh[imageId].width + 3;
                }
                if (DAT_TextManagerObject::instance.field_0x24) {
                    DAT_TextManagerObject::instance.field_0x24 = 0;
                }
                if (DAT_TextManagerObject::instance.field_0x28) {
                    DAT_TextManagerObject::instance.field_0x28 = 0;
                }
            }
            if (blendStrength == 32) {
                return;
            }
            if (DAT_TextManagerObject::instance.field_0x14 == 0) {
                int const top = yPos - DAT_GMImageHeaders::instance.imh[imageId].tileOffset;
                MACRO_CALL_MEMBER(PencilRenderCore_Func::drawColorBox, DAT_PencilRenderCore::ptr)(xPos - 1, top - 2,
                    DAT_GMImageHeaders::instance.imh[imageId].width + xPos + 1, top + lineHeight + 2,
                    COL_WHITE::instance.shortValue);
            }
            if (DAT_TextManagerObject::instance.helpTextLinkActive) {
                MACRO_CALL_MEMBER(PencilRenderCore_Func::drawLine, DAT_PencilRenderCore::ptr)(
                    xPos, yPos + 2, DAT_GMImageHeaders::instance.imh[imageId].width + xPos, yPos + 2, fillColor);
            }
            switch (renderType) {
            case Text::FRT_COLOR:
                MACRO_CALL_MEMBER(TextureRenderCore_Func::renderTgxWithColorUnk, this)(xPos,
                    yPos - DAT_GMImageHeaders::instance.imh[imageId].tileOffset,
                    DAT_GMImageHeaders::instance.imh[imageId].width, DAT_GMImageHeaders::instance.imh[imageId].height,
                    imageSource, fillColor);
                break;
            case Text::FRT_BLENDED_COLOR:
                MACRO_CALL_MEMBER(TextureRenderCore_Func::renderTgxWithColorAndBlendingUnk, this)(xPos,
                    yPos - DAT_GMImageHeaders::instance.imh[imageId].tileOffset,
                    DAT_GMImageHeaders::instance.imh[imageId].width, DAT_GMImageHeaders::instance.imh[imageId].height,
                    imageSource, fillColor, blendStrength);
                break;
            case Text::FRT_RAW:
                MACRO_CALL_MEMBER(TextureRenderCore_Func::renderFunctionResponsibleForManyGameObjects, this)(xPos,
                    yPos - DAT_GMImageHeaders::instance.imh[imageId].tileOffset,
                    DAT_GMImageHeaders::instance.imh[imageId].width, DAT_GMImageHeaders::instance.imh[imageId].height,
                    imageSource);
                break;
            }
        }

    }
}
}
