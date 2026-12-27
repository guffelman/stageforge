import Empty from "../controls/Empty";
import type {Panel, PanelProps} from "../controls/panel";
import {useLatest} from "../state/store";
import EffectsPanel from "./content/EffectsPanel";
import ItemsPanel from "./content/ItemsPanel";
import LinkPanel from "./content/LinkPanel";
import MenuPanel from "./content/MenuPanel";
import {ITEMS_TAB} from "./content/modItems";
import MovesPanel, {MOVES_TAB} from "./content/MovesPanel";
import PeoplePanel, {PEOPLE_TAB} from "./content/PeoplePanel";
import {EFFECTS_TAB} from "./effects";
import CutscenePanel from "./story/CutscenePanel";
import {CUTSCENES} from "./story/cutscenes";
import {MISSIONS} from "./story/missions";
import MissionsPanel from "./story/MissionsPanel";
import StoryFlags from "./story/StoryFlags";
import TalkPanel from "./story/TalkPanel";
import {TALKS} from "./story/talks";

function PlayerPanel({height, send}: PanelProps) {
  const {status} = useLatest("player");
  if (status === null) return <Empty icon="person" text="Press Play to see Link here" height={height} />;
  return <LinkPanel status={status} send={send} />;
}

export const PLAYER_PANEL: Panel = {key: "link", title: "Link", icon: "person", Panel: PlayerPanel};

export const STORY_PANELS: Panel[] = [
  {key: PEOPLE_TAB, title: "People", icon: "person", Panel: PeoplePanel},
  {key: TALKS, title: "Dialog", icon: "talk", Panel: TalkPanel},
  {key: CUTSCENES, title: "Cutscenes", icon: "scene", Panel: CutscenePanel},
  {key: MOVES_TAB, title: "Moves", icon: "path", Panel: MovesPanel},
  {key: MISSIONS, title: "Missions", icon: "check", Panel: MissionsPanel},
  {key: "story", title: "Story", icon: "story", Panel: StoryFlags},
  {key: ITEMS_TAB, title: "Items", icon: "item", Panel: ItemsPanel},
  {key: EFFECTS_TAB, title: "Effects", icon: "weather", Panel: EffectsPanel},
];

export const MENU_PANEL: Panel = {key: "menu", title: "Menu", icon: "switch", Panel: MenuPanel};
