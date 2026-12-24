import {useState} from "react";

import Icon from "./Icon";
import type {Send} from "./protocol";

export default function NewFolder({parent, send}: {parent: string; send: Send}) {
  const [name, setName] = useState<string | null>(null);
  if (name === null) {
    return (
      <button className="action" onClick={() => setName("")}>
        <Icon name="folder" size={12} />
        <span>New folder</span>
      </button>
    );
  }
  const finish = () => {
    if (name.trim() !== "") send({type: "addFolder", parent, name: name.trim()});
    setName(null);
  };
  return (
    <input
      className="input folder-name"
      autoFocus
      placeholder="Name of the folder"
      value={name}
      onChange={(event) => setName(event.target.value)}
      onBlur={finish}
      onKeyDown={({key}) => {
        if (key === "Enter") finish();
        if (key === "Escape") setName(null);
      }}
    />
  );
}
