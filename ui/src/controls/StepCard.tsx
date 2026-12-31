import type {ReactNode} from "react";

import Icon, {COLORS, type IconName} from "./Icon";

export interface StepLook {
  title: string;
  add: string;
  icon: IconName;
  color: string;
}

interface CardProps {
  look: StepLook;
  at: number;
  count: number;
  onMove: (to: number) => void;
  onRemove: (() => void) | null;
  children: ReactNode;
}

export default function StepCard({look: {title, icon, color}, at, count, onMove, onRemove, children}: CardProps) {
  return (
    <div className="step" style={{borderLeftColor: color}}>
      <div className="step-head">
        <Icon name={icon} size={13} color={color} />
        <span className="strong">{title}</span>
        <div className="grow" />
        <button className="tool-button" disabled={at === 0} onClick={() => onMove(at - 1)}>
          <Icon name="up" size={11} />
        </button>
        <button className="tool-button" disabled={at === count - 1} onClick={() => onMove(at + 1)}>
          <Icon name="down" size={11} />
        </button>
        <button className="tool-button" disabled={onRemove === null} onClick={() => onRemove?.()}>
          <Icon name="remove" size={12} color={COLORS.remove} />
        </button>
      </div>
      {children}
    </div>
  );
}

export function AddStep<Kind extends string>({looks, onAdd}: {looks: Record<Kind, StepLook>; onAdd: (kind: Kind) => void}) {
  return (
    <div className="actions">
      {(Object.keys(looks) as Kind[]).map((kind) => (
        <button key={kind} className="action small" onClick={() => onAdd(kind)}>
          <Icon name={looks[kind].icon} size={11} color={looks[kind].color} />
          <span>{looks[kind].add}</span>
        </button>
      ))}
    </div>
  );
}

export const swapped = <Item,>(items: Item[], at: number, other: number) => items.with(at, items[other]).with(other, items[at]);
