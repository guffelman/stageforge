import type {Command, ListedObject} from "../state/protocol";
import {setPicking, useLatest} from "../state/store";

interface Props {
  owner: number;
  name: string;
  title: string;
  command: (picked: ListedObject) => Command;
}

export default function PickObject({owner, name, title, command}: Props) {
  const picking = useLatest("picking");
  const waiting = picking?.owner === owner && picking.name === name;
  return (
    <div className="value">
      {waiting && <span className="quiet">Click an object</span>}
      <button className="link" onClick={() => setPicking(waiting ? null : {owner, name, command})}>
        {waiting ? "Cancel" : title}
      </button>
    </div>
  );
}
