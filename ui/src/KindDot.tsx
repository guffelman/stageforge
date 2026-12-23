import {KIND_COLORS} from "./kinds";
import type {Kind} from "./protocol";

export default function KindDot({kind}: {kind: Kind}) {
  return <div className="dot" style={{background: KIND_COLORS[kind]}} />;
}
