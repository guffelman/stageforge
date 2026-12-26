import {useState} from "react";

import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import TextField from "../controls/TextField";
import {stageTitle} from "../courage";
import type {Send} from "../state/protocol";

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
      <Subject icon="piece" color={COLORS.stage} title="Pick a piece" note={stageTitle(stage)} />
      <Section title="Piece">
        <span className="quiet">
          Click a tree, a house or a rock. Click more of it to add what is missing, or a lit part to leave it out
        </span>
        {parts > 0 && (
          <>
            <Row label="Name">
              <TextField value={name} onCommit={setTitle} />
            </Row>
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
