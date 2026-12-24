#pragma once

#include "editor/editor.hpp"
#include "editor/live_stage.hpp"
#include "play/playtest.hpp"

namespace stageforge {

void startGame(Editor& editor, Playtest& playtest, LiveStage& live);
void moveGame(Editor& editor, Playtest& playtest, LiveStage& live);

}  // namespace stageforge
