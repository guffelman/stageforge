import type {CrElement} from "@getcreact/creact";
import {useEffect, useRef, useState} from "react";

import Dialog from "../controls/Dialog";
import {COLORS} from "../controls/Icon";
import type {CreateCommand, Send} from "../state/protocol";
import {closeQuestion} from "../state/store";
import {usePlaceWord} from "./placeWord";

export default function NameStage({command, send}: {command: CreateCommand; send: Send}) {
  const {one} = usePlaceWord();
  const [title, setTitle] = useState("");
  const field = useRef<CrElement>(null);
  useEffect(() => field.current?.focus(), []);
  const make = () => {
    if (title.trim() === "") return;
    closeQuestion();
    send({...command, title: title.trim()});
  };
  return (
    <Dialog
      icon="stage"
      color={COLORS.stage}
      title={`Name your new ${one}`}
      note="It starts as an empty field"
      actions={[{title: `Make the ${one}`, onPick: make, disabled: title.trim() === ""}, {title: "Not now", onPick: closeQuestion}]}
      onClose={closeQuestion}
    >
      <div className="dialog-field">
        <input ref={field} className="input" placeholder={`Name of the ${one}`} value={title} onChange={(event) => setTitle(event.target.value)} />
      </div>
    </Dialog>
  );
}
