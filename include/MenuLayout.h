#pragma once
#include "ArcadeSelection.h"
#include <stdint.h>

namespace game {
// Five 18-pixel rows at 240x135, retaining 14-pixel-high custom lettering.
struct MenuLayout {
 static constexpr uint8_t PerPage=5;
 static constexpr uint8_t PageCount=uint8_t((WorldCount+PerPage-1)/PerPage);
 static constexpr uint8_t pageFor(uint8_t selection) { return uint8_t(selection/PerPage); }
 static constexpr uint8_t firstOnPage(uint8_t selection) { return uint8_t(pageFor(selection)*PerPage); }
 static constexpr uint8_t entriesOnPage(uint8_t selection) {
   return uint8_t((WorldCount-firstOnPage(selection))<PerPage?(WorldCount-firstOnPage(selection)):PerPage);
 }
};
static_assert(MenuLayout::PageCount==2,"Eight options need two pages of five and three");
}
