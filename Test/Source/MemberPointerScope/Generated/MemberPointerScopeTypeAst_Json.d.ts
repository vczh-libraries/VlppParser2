export type Component = Member | Pointer;

export interface Name {
    $ast: "Name";
    id: string;
    parent: Name | null;
    root: string;
}

export interface Base {
    $ast: "Base";
    builtin: string;
    leading: string;
    name: Name | null;
    trailing: string;
}

export interface Member {
    $ast: "Member";
    argument: Name | null;
}

export interface Pointer {
    $ast: "Pointer";
}

export interface Declarator {
    $ast: "Declarator";
    inner: Declarator | null;
    parameter: Type | null;
    prefix: (Component | null)[];
}

export interface Type {
    $ast: "Type";
    base: Base | null;
    declarator: Declarator | null;
}

