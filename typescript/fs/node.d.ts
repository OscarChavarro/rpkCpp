// The part of the Node modules used by the VITRAL fs files taken here:
// rpk TS has no @types/node
declare module "node:fs" {
  export type Stats = any;
  export const constants: any;
  export function accessSync(...args: any[]): any;
  export function closeSync(...args: any[]): any;
  export function existsSync(...args: any[]): any;
  export function fstatSync(...args: any[]): any;
  export function ftruncateSync(...args: any[]): any;
  export function mkdirSync(...args: any[]): any;
  export function openSync(...args: any[]): any;
  export function readSync(...args: any[]): any;
  export function renameSync(...args: any[]): any;
  export function statSync(...args: any[]): any;
  export function writeSync(...args: any[]): any;
}

declare module "node:path" {
  export const delimiter: string;
  export const sep: string;
  export function isAbsolute(path: string): boolean;
}

declare module "node:zlib" {
  export const constants: any;
  export function gunzipSync(...args: any[]): Uint8Array;
}
