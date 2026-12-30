#pragma once
#include <functional>
namespace tr {
class Data;
struct Game;
using Observer = std::function<void(const Game&)>;
void observeCampaign(const Data&, const Observer&);
void testVisual(const Data&);
}
