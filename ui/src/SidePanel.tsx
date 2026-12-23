import {useMemo} from "react";

import GroupPanel from "./GroupPanel";
import Inspector from "./Inspector";
import LandPanel from "./LandPanel";
import LightPanel from "./LightPanel";
import PiecePanel from "./PiecePanel";
import type {Clips, EditorState, ListedObject, Places, Play, Send} from "./protocol";
import StagePanel from "./StagePanel";

interface Props {
  stage: string;
  state: EditorState;
  objects: ListedObject[];
  places: Places;
  clips: Clips;
  scripts: string[];
  play: Play;
  send: Send;
}

export default function SidePanel({stage, state, objects, places, clips, scripts, play, send}: Props) {
  const {mode, land, pickedParts, selected, chosen} = state;
  const group = useMemo(() => {
    const ids = new Set(chosen);
    return objects.filter(({id}) => ids.has(id));
  }, [objects, chosen]);

  if (mode === "land") return <LandPanel brush={land} send={send} />;
  if (mode === "pieces") return <PiecePanel stage={stage} parts={pickedParts} send={send} />;
  if (group.length > 1) return <GroupPanel objects={group} send={send} />;
  if (selected === null) return <StagePanel play={play} stage={stage} scripts={scripts} send={send} />;
  if (selected.light !== null) {
    const {id, light} = selected;
    return (
      <LightPanel
        light={light}
        hour={state.hour}
        stages={places.stages}
        send={send}
        onChange={(next, live) => send({type: "edit", id, light: next, live})}
      />
    );
  }
  return (
    <Inspector
      key={selected.id}
      stage={stage}
      object={selected}
      objects={objects}
      places={places}
      clips={clips}
      scripts={scripts}
      send={send}
    />
  );
}
