import {useEffect} from "react";

import {placeOfScript} from "../project/plugins";
import type {ListedObject, ListedScript, Send} from "../state/protocol";
import {setPicking, useLatest} from "../state/store";

export function scriptOf(scripts: ListedScript[], stage: string, {script, name}: ListedObject) {
  const place = script === "" ? {stage: "", name} : placeOfScript(script, stage);
  return scripts.find((one) => one.stage === place.stage && one.name === place.name);
}

export function useLinkPicking(send: Send) {
  const picking = useLatest("picking");
  const {selected} = useLatest("state");
  useEffect(() => {
    if (picking === null || selected === null || selected.id === picking.owner) return;
    setPicking(null);
    send(picking.command(selected));
    send({type: "select", id: picking.owner});
  }, [picking, selected, send]);
}
