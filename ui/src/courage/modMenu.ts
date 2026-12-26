import {freeName, nameOf} from "../luau/scriptNames";
import type {MenuPiece, PieceKind} from "../state/protocol";

const NEW_PIECES: Record<PieceKind, MenuPiece> = {
  heading: {kind: "heading", text: "Heading"},
  text: {kind: "text", text: "Tell the player something"},
  missions: {kind: "missions", text: "Missions"},
  switch: {kind: "switch", text: "New switch", value: false},
  choice: {kind: "choice", text: "New choice", choices: ["Easy", "Normal", "Hard"], value: "Normal"},
  number: {kind: "number", text: "New number", least: 0, most: 10, step: 1, value: 5},
  button: {kind: "button", text: "New button", action: "give_rupees", value: 10},
};

const STILL: PieceKind[] = ["heading", "text", "missions"];
export const isStill = (kind: PieceKind) => STILL.includes(kind);

const keyFor = (pieces: MenuPiece[], text: string) =>
  freeName(
    pieces.map(({key}) => key),
    nameOf(text, "setting"),
  );

export function newPiece(pieces: MenuPiece[], kind: PieceKind): MenuPiece {
  const piece = NEW_PIECES[kind];
  const isSetting = !isStill(kind) && kind !== "button";
  return isSetting ? {...piece, key: keyFor(pieces, piece.text)} : piece;
}

export function renamed(pieces: MenuPiece[], piece: MenuPiece, text: string): MenuPiece {
  const followsText = piece.key?.replace(/_\d+$/, "") === nameOf(piece.text, "setting");
  if (!followsText) return {...piece, text};
  return {...piece, text, key: keyFor(pieces.filter((other) => other !== piece), text)};
}

export function withChoices(piece: MenuPiece, text: string): MenuPiece {
  const choices = [...new Set(text.split(",").map((choice) => choice.trim()))].filter((choice) => choice !== "");
  if (choices.length === 0) return piece;
  const value = choices.includes(String(piece.value)) ? piece.value : choices[0];
  return {...piece, choices, value};
}

export function withNumbers(piece: MenuPiece, part: Partial<MenuPiece>): MenuPiece {
  const next = {...piece, ...part};
  const {least = 0, most = 0} = next;
  return {...next, value: Math.min(most, Math.max(least, Number(next.value)))};
}
