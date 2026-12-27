import {useEffect, useMemo, useState, type ReactNode} from "react";

import {toggled} from "./filter";
import Icon, {COLORS} from "./Icon";
import List from "./List";
import {parentsOf, rowsOf, type TreeNode} from "./treeNodes";

const INDENT = 14;

interface Props<T> {
  nodes: TreeNode<T>[];
  shown: string | null;
  marked: ReadonlySet<string>;
  openAll?: boolean;
  height: number;
  onPick: (node: TreeNode<T>, adds: boolean) => void;
  onPoint?: (node: TreeNode<T> | null) => void;
  extras?: (node: TreeNode<T>) => ReactNode;
}

export default function Tree<T>({nodes, shown, marked, openAll = false, height, onPick, onPoint, extras}: Props<T>) {
  const [turned, setTurned] = useState<ReadonlySet<string>>(new Set());
  const rows = useMemo(() => rowsOf(nodes, turned, openAll), [nodes, turned, openAll]);
  const turn = (key: string) => setTurned(toggled(turned, key));
  useEffect(() => {
    if (shown === null) return;
    const closed = (parentsOf(nodes, shown) ?? []).filter(({key, startsOpen = false}) => turned.has(key) === startsOpen);
    if (closed.length === 0) return;
    const next = new Set(turned);
    for (const {key, startsOpen = false} of closed) startsOpen ? next.delete(key) : next.add(key);
    setTurned(next);
  }, [shown]);

  const at = rows.findIndex(({node}) => node.key === shown);
  return (
    <List items={rows} height={height} shown={at < 0 ? undefined : at} keyOf={({node}) => node.key}>
      {({node, depth, open}) => {
        const hasChildren = (node.children?.length ?? 0) > 0;
        return (
          <div
            className={marked.has(node.key) ? "line chosen" : "line"}
            style={{paddingLeft: 4}}
            onPointerEnter={() => onPoint?.(node)}
            onPointerLeave={() => onPoint?.(null)}
            onClick={({shiftKey}) => (node.value === undefined ? turn(node.key) : onPick(node, shiftKey))}
          >
            {Array.from({length: depth}, (_, level) => (
              <div key={level} className="tree-guide" style={{width: INDENT}} />
            ))}
            <div
              className="tree-turn"
              onClick={(event) => {
                if (!hasChildren) return;
                event.stopPropagation();
                turn(node.key);
              }}
            >
              {hasChildren && <Icon name={open ? "closed" : "open"} size={9} color={COLORS.quiet} />}
            </div>
            <Icon name={node.icon} size={13} color={node.color} />
            <span className={depth === 0 ? "line-name strong" : "line-name"}>{node.title}</span>
            {node.code !== undefined && <span className="code">{node.code}</span>}
            <div className="grow" />
            {extras?.(node)}
            {node.count !== undefined && <span className="tree-count">{node.count}</span>}
          </div>
        );
      }}
    </List>
  );
}
