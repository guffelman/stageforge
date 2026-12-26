#pragma once

#include "editor/editor.hpp"
#include "editor/live_stage.hpp"
#include "play/playtest.hpp"

namespace stageforge {

void startGame(Editor& editor, Playtest& playtest, LiveStage& live, const StartPoint& start);
void moveGame(Editor& editor, Playtest& playtest, LiveStage& live, const StartPoint& start);
void testObject(Editor& editor, Playtest& playtest, LiveStage& live, const Object& object,
                std::vector<stagekit::StageBit> bits);
void restartHere(Editor& editor, Playtest& playtest, LiveStage& live);

}  // namespace stageforge
