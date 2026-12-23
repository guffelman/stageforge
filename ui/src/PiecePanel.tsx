import {useState} from "react";

import {stageTitle} from "./names";
import type {Send} from "./protocol";
import Section from "./Section";
import TextField from "./TextField";

interface Props {
  stage: string;
  parts: number;
  send: Send;
}

export default function PiecePanel({stage, parts, send}: Props) {
  const [title, setTitle] = useState("");
  const name = title || `${stageTitle(stage)} piece`;
  return (
    <div className="inspector">
      <Section title="Pick a piece">
        <span className="quiet">
          Click a tree, a house or a rock. Click more of it to add what is missing, or a lit part to leave it out
        </span>
        {parts > 0 && (
          <>
            <span className="setting">Name</span>
            <TextField value={name} onCommit={setTitle} />
            <div className="actions">
              <button className="action primary" onClick={() => send({type: "keepPiece", title: name})}>
                Keep it
              </button>
              <button className="action" onClick={() => send({type: "clearPiece"})}>
                Start over
              </button>
            </div>
          </>
        )}
        <div className="actions">
          <button className="action" onClick={() => send({type: "mode", mode: "edit"})}>
            Done picking
          </button>
        </div>
      </Section>
    </div>
  );
}
