import {useMemo} from "react";

import GroupPanel from "../object/GroupPanel";
import PropInspector from "../object/PropInspector";
import WholePanel from "../object/WholePanel";
import Inspector from "../object/Inspector";
import BarrierPanel from "../stage/BarrierPanel";
import LandPanel from "../stage/LandPanel";
import LightPanel from "../stage/LightPanel";
import PiecePanel from "../stage/PiecePanel";
import PlacePanel, {useOpenPlace} from "../stage/PlacePanel";
import StagePanel from "../stage/StagePanel";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

export default function SidePanel({send}: {send: Send}) {
  const {stage, objects} = useLatest("scene");
  const {barrier, mode, land, pickedParts, selected, selectedIds, dayPart} = useLatest("state");
  const {names: stages} = useLatest("stages");
  const place = useOpenPlace();
  const group = useMemo(() => {
    const ids = new Set(selectedIds);
    return objects.filter(({id}) => ids.has(id));
  }, [objects, selectedIds]);

  if (mode === "barrier") return <BarrierPanel {...barrier} send={send} />;
  if (mode === "land") return <LandPanel brush={land} send={send} />;
  if (mode === "pieces") return <PiecePanel stage={stage} parts={pickedParts} send={send} />;
  if (place !== undefined && selectedIds.length > 1) return <WholePanel count={selectedIds.length} touched={group} send={send} />;
  if (group.length > 1) return <GroupPanel objects={group} send={send} />;
  if (selected === null && place !== undefined) return <PlacePanel place={place} />;
  if (selected === null) return <StagePanel send={send} />;
  if (selected.kind === "prop") return <PropInspector key={selected.id} object={selected} send={send} />;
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
