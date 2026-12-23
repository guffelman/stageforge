import {useEffect, useState} from "react";

import type {Send} from "./protocol";

const MENU_BAR = 24;
const TOOLBAR = 38;
const STATUS = 24;
const SPLITTER = 4;
const MIN_DOCK = 180;
const MIN_BOTTOM = 110;
const MIN_VIEW = 240;

const clamp = (value: number, low: number, high: number) => Math.max(low, Math.min(value, Math.max(low, high)));

export function useLayout(send: Send, menuBar: boolean) {
  const [size, setSize] = useState({width: window.innerWidth, height: window.innerHeight});
  const [left, setLeft] = useState(250);
  const [right, setRight] = useState(290);
  const [bottom, setBottom] = useState(210);
  useEffect(() => {
    const resized = () => setSize({width: window.innerWidth, height: window.innerHeight});
    window.addEventListener("resize", resized);
    return () => window.removeEventListener("resize", resized);
  }, []);

  const x = left + SPLITTER;
  const y = TOOLBAR + (menuBar ? MENU_BAR : 0);
  const width = size.width - left - right - SPLITTER * 2;
  const height = size.height - y - STATUS - bottom - SPLITTER;
  useEffect(() => send({type: "viewport", x, y, width, height}), [send, x, y, width, height]);

  return {
    width: size.width,
    left,
    right,
    bottom,
    view: {x, y, width, height},
    setLeft: (value: number) => setLeft(clamp(value, MIN_DOCK, size.width - right - MIN_VIEW)),
    setRight: (value: number) => setRight(clamp(value, MIN_DOCK, size.width - left - MIN_VIEW)),
    setBottom: (value: number) => setBottom(clamp(value, MIN_BOTTOM, size.height - y - STATUS - MIN_VIEW)),
  };
}
