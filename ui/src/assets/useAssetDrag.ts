import {useState} from "react";

import type {Asset} from "./assets";
import {followPointer} from "../controls/drag";
import type {Send} from "../state/protocol";

const START = 6;

interface Held {
  title: string;
  x: number;
  y: number;
}

export function useAssetDrag(send: Send) {
  const [held, setHeld] = useState<Held | null>(null);
  const grab = ({title, actions}: Asset, event: {clientX: number; clientY: number}) => {
    const command = actions.find(({places}) => places)?.command;
    if (command === undefined) return;
    const {clientX, clientY} = event;
    let at: {x: number; y: number} | null = null;
    const move = (dx: number, dy: number) => {
      if (at === null && Math.hypot(dx, dy) < START) return;
      at = {x: clientX + dx, y: clientY + dy};
      setHeld({title, ...at});
    };
    followPointer(event, move, () => {
      setHeld(null);
      if (at !== null) send({type: "placeAt", ...at, command});
    });
  };
  return {held, grab};
}
