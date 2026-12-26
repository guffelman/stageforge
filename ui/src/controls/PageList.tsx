import type {ReactNode} from "react";

import {useGoTo} from "../state/store";
import Icon, {type IconName} from "./Icon";
import NameButton from "./NameButton";

interface Page {
  number: number;
  name: string;
}

interface Props {
  pages: Page[];
  shown?: number;
  placeOf: (number: number) => string;
  icon: IconName;
  color: string;
  title: string;
  onCreate: (name: string) => void;
  children?: ReactNode;
}

export default function PageList({pages, shown, placeOf, icon, color, title, onCreate, children}: Props) {
  const goTo = useGoTo();
  return (
    <div className="settings-pages">
      {pages.map(({number, name}) => (
        <div key={number} className={number === shown ? "page on" : "page"} onClick={() => goTo(placeOf(number))}>
          <Icon name={icon} size={13} color={color} />
          <span className="line-name">{name}</span>
        </div>
      ))}
      <NameButton icon="add" title={title} hint="Name" onName={onCreate} />
      {children}
    </div>
  );
}
