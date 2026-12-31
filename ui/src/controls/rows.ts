export interface Rows<T> {
  total: number;
  at: (index: number) => T | undefined;
  want: (first: number, last: number) => void;
}

export const rowsOf = <T,>(items: readonly T[]): Rows<T> => ({total: items.length, at: (index) => items[index], want: () => undefined});
