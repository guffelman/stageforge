import type {ComponentType} from "react";

import type {GamePart, Send, WorldPart} from "../state/protocol";
import type {IconName} from "./Icon";

export interface PanelProps {
  width: number;
  height: number;
  send: Send;
}

export interface Tab<Key> {
  key: Key;
  title: string;
  icon: IconName;
}

export interface Panel extends Tab<string> {
  Panel: ComponentType<PanelProps>;
  needs?: (GamePart | WorldPart)[];
  game?: string;
}
