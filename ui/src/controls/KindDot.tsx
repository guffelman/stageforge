import type {Kind} from "../state/protocol";
import {KIND_COLORS} from "./kinds";

export default function KindDot({kind}: {kind: Kind}) {
  return <div className="dot" style={{background: KIND_COLORS[kind]}} />;
}
