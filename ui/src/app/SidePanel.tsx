import {useMemo} from "react";

import GroupPanel from "../object/GroupPanel";
import Inspector from "../object/Inspector";
import BarrierPanel from "../stage/BarrierPanel";
import LandPanel from "../stage/LandPanel";
import LightPanel from "../stage/LightPanel";
import PiecePanel from "../stage/PiecePanel";
import StagePanel from "../stage/StagePanel";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

export default function SidePanel({send}: {send: Send}) {
  const {stage, objects} = useLatest("scene");
  const {barrier, mode, land, pickedParts, selected, selectedIds, dayPart} = useLatest("state");
  const {names: stages} = useLatest("stages");
  const group = useMemo(() => {
    const ids = new Set(selectedIds);
    return objects.filter(({id}) => ids.has(id));
  }, [objects, selectedIds]);

  if (mode === "barrier") return <BarrierPanel {...barrier} send={send} />;
  if (mode === "land") return <LandPanel brush={land} send={send} />;
  if (mode === "pieces") return <PiecePanel stage={stage} parts={pickedParts} send={send} />;
  if (group.length > 1) return <GroupPanel objects={group} send={send} />;
  if (selected === null) return <StagePanel send={send} />;
  if (selected.light !== null) {
    const {id, light} = selected;
    return (
      <LightPanel
        light={light}
        dayPart={dayPart}
        stages={stages}
        send={send}
        onChange={(next, preview) => send({type: "edit", id, light: next, preview})}
      />
    );
  }
  return (
    <Inspector key={selected.id} object={selected} send={send} />
  );
}
