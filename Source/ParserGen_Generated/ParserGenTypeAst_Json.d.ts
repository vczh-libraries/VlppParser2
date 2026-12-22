export type PropType = "Token" | "Type" | "Array";

export type Type = Enum | Class;

export interface Type_Common {
    attPublic: string;
    name: string;
}

export interface EnumItem {
    $ast: "EnumItem";
    name: string;
}

export interface Enum extends Type_Common {
    $ast: "Enum";
    items: (EnumItem | null)[];
}

export interface ClassProp {
    $ast: "ClassProp";
    attEscaping: string;
    name: string;
    propType: PropType;
    propTypeName: string;
}

export interface Class extends Type_Common {
    $ast: "Class";
    attSealed: string;
    attAmbiguous: string;
    baseClass: string;
    props: (ClassProp | null)[];
}

export interface AstFile {
    $ast: "AstFile";
    types: (Type | null)[];
}

