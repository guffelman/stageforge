import {useState} from "react";

import Icon from "../controls/Icon";
import type {Send} from "../state/protocol";
import UsesList from "./UsesList";

export default function WhereUsed({model, send}: {model: string; send: Send}) {
  const [shown, setShown] = useState(false);
  if (shown) return <UsesList model={model} send={send} />;
  return (
    <button className="action wide" onClick={() => setShown(true)}>
      <Icon name="search" size={12} />
      <span>Show where it is used</span>
    </button>
  );
}
