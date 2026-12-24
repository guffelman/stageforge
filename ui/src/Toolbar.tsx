import {useMemo} from "react";

import Icon, {COLORS} from "./Icon";
import {stageTitle} from "./names";
import PlayMenu from "./PlayMenu";
import type {Send} from "./protocol";
import {numbersOf} from "./sceneItems";
import {PROJECT_PAGE} from "./settingsPages";
import {useGoTo, useLatest} from "./store";
import TimeSlider from "./TimeSlider";
import Versions from "./Versions";

export default function Toolbar({send}: {send: Send}) {
  const {name} = useLatest("project");
  const {stage, objects} = useLatest("scene");
  const {unsaved, layer, room, hour} = useLatest("state");
  const goTo = useGoTo();
  const layers = useMemo(() => numbersOf(objects, "layer"), [objects]);
  return (
    <div className="toolbar">
      <div className="toolbar-side">
        <button className="tool-text project-name" onClick={() => goTo(PROJECT_PAGE)}>
          <Icon name="project" color={COLORS.chest} />
          <span className="line-name">{name}</span>
        </button>
        <div className="divider" />
        <Icon name="stage" size={16} color={COLORS.stage} />
        <span className="stage-name">{stage === "" ? "No stage open" : stageTitle(stage)}</span>
        {stageTitle(stage) !== stage && <span className="code">{stage}</span>}
        <button className={unsaved ? "tool-text primary" : "tool-text"} onClick={() => send({type: "save"})}>
          <Icon name="save" color={unsaved ? COLORS.white : COLORS.quiet} />
          <span>{unsaved ? "Save changes" : "Saved"}</span>
        </button>
      </div>
      <PlayMenu disabled={stage === ""} send={send} />
      <div className="toolbar-side end">
        <Versions stage={stage} room={room} layers={layers} shown={layer} send={send} />
        <TimeSlider hour={hour} onChange={(next) => send({type: "hour", hour: next})} />
      </div>
    </div>
  );
}
