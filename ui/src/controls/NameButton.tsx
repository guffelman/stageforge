import {useState} from "react";

import {useFinish} from "../state/typing";
import Icon, {type IconName} from "./Icon";

interface Props {
  icon: IconName;
  title: string;
  hint: string;
  onName: (name: string) => void;
}

export default function NameButton({icon, title, hint, onName}: Props) {
  const [name, setName] = useState<string | null>(null);
  const finish = () => {
    if (name !== null && name.trim() !== "") onName(name.trim());
    setName(null);
  };
  useFinish(finish);
  if (name === null) {
    return (
      <button className="action" onClick={() => setName("")}>
        <Icon name={icon} size={12} />
        <span>{title}</span>
      </button>
    );
  }
  return (
    <input
      className="input folder-name"
      autoFocus
      placeholder={hint}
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
