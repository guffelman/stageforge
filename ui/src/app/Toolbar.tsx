import {useMemo} from "react";

import Icon, {COLORS} from "../controls/Icon";
import TimeSlider from "../controls/TimeSlider";
import PlayMenu from "../play/PlayMenu";
import Versions from "../project/Versions";
import {numbersOf} from "../stage/sceneItems";
import StagePicker from "../stage/StagePicker";
import Weathers from "../stage/Weathers";
import type {Send} from "../state/protocol";
import {useGoTo, useLatest} from "../state/store";
import JumpPicker from "../world/JumpPicker";

export default function Toolbar({send}: {send: Send}) {
  const {name} = useLatest("project");
  const {stage, objects} = useLatest("scene");
  const {unsaved, layer, room, hour} = useLatest("state");
  const goTo = useGoTo();
  const layers = useMemo(() => numbersOf(objects, "layer"), [objects]);
  return (
    <div className="toolbar">
      <div className="toolbar-side">
        <button className="tool-text project-name" onClick={() => goTo("overview")}>
          <Icon name="project" color={COLORS.chest} />
          <span className="line-name">{name}</span>
        </button>
        <div className="divider" />
        <StagePicker send={send} />
        <JumpPicker send={send} />
        <button className={unsaved ? "tool-text primary" : "tool-text"} onClick={() => send({type: "save"})}>
          <Icon name="save" color={unsaved ? COLORS.white : COLORS.quiet} />
          <span>{unsaved ? "Save changes" : "Saved"}</span>
        </button>
      </div>
      <PlayMenu disabled={stage === ""} send={send} />
      <div className="toolbar-side end">
        <Versions stage={stage} room={room} layers={layers} shown={layer} send={send} />
        <Weathers send={send} />
        <TimeSlider hour={hour} onChange={(next) => send({type: "hour", hour: next})} />
      </div>
    </div>
  );
}
