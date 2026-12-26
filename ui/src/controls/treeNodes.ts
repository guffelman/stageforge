import type {IconName} from "./Icon";

export interface TreeNode<T = unknown> {
  key: string;
  title: string;
  icon: IconName;
  color: string;
  code?: string;
  count?: number;
  startsOpen?: boolean;
  value?: T;
  children?: TreeNode<T>[];
}

export interface TreeRow<T> {
  node: TreeNode<T>;
  depth: number;
  open: boolean;
}

export function rowsOf<T>(nodes: TreeNode<T>[], turned: ReadonlySet<string>, openAll: boolean, depth = 0): TreeRow<T>[] {
  return nodes.flatMap((node): TreeRow<T>[] => {
    const {children = []} = node;
    const open = children.length > 0 && (openAll || turned.has(node.key) !== (node.startsOpen ?? false));
    const row = {node, depth, open};
    return open ? [row, ...rowsOf(children, turned, openAll, depth + 1)] : [row];
  });
}

export function parentsOf<T>(nodes: TreeNode<T>[], key: string): TreeNode<T>[] | null {
  for (const node of nodes) {
    if (node.key === key) return [];
    const below = parentsOf(node.children ?? [], key);
    if (below !== null) return [node, ...below];
  }
  return null;
}
