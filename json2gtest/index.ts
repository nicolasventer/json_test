import fs from "fs";
import path from "path";
import mustache from "mustache";
// @ts-expect-error cannot handle raw
import tpl from "./google_tests.cpp.mustache?raw";

type Operator = "EQ" | "FLOAT_EQ" | "NE" | "GT" | "GE" | "LT" | "LE" | "NEAR";

type Step =
	| ["reset_expect"]
	| ["sleep_ms", number]
	| ["receive", string, any]
	| ["periodic_receive", number, string, any]
	| ["periodic_receive", "stop", string]
	| ["periodic_receive", "stop", string, any]
	| ["expect_send", string, any]
	| ["periodic_expect_send", number, string, any]
	| ["periodic_expect_send", "stop", string]
	| ["periodic_expect_send", "stop", string, any]
	| ["expect_not_send", string]
	| ["expect_not_send", string, any]
	| ["periodic_expect_not_send", number, string]
	| ["periodic_expect_not_send", "stop", string]
	| ["periodic_expect_not_send", number, string, any]
	| ["periodic_expect_not_send", "stop", string, any];

type JsonTest = {
	name: string;
	references: string[];
	steps: Step[];
};

type JsonTestSuite = {
	name: string;
	use_virtual_time: boolean;
	config_override?: Record<string, any>;
	tests: JsonTest[];
};

type TypeInfo = {
	topicList: string[];
	enumFieldMap: Record<string, string>;
	isCan: boolean;
};

type TypeCatalog = Record<string, TypeInfo>;

export type FieldView = {
	path: string;
	value: string;
	lhs: string;
	isEnum: boolean;
	operator: Operator;
	epsilon: string;
	integer_near: boolean;
	is_resize: boolean;
	is_size: boolean;
};

type ListKind = "contains" | "not_contains" | "eq" | "ne";

type VectorCheck = "CONTAINS" | "NOT_CONTAINS" | "LIST_NE";

type VectorView = {
	path: string;
	check: VectorCheck;
	elements: Array<{ expr: string }>;
};

type CanView = {
	topic_with_slash: string;
	pgn: string;
	data: string;
	pgn_text: string;
	source_comment: string[];
};

type StepView = {
	blank_before: boolean;
	is_reset: boolean;
	is_sleep: boolean;
	is_receive: boolean;
	is_periodic_receive: boolean;
	is_expect_send: boolean;
	is_periodic_expect_send: boolean;
	is_expect_not_send: boolean;
	is_periodic_expect_not_send: boolean;
	is_stop: boolean;
	is_can: boolean;
	ms: string;
	handle_name: string;
	replaced_handle: string;
	type_name: string;
	topic_pascal: string;
	var_name: string;
	topic_key: string;
	comment_lines: string[];
	fields: FieldView[];
	vectors: VectorView[];
	can: CanView;
};

type StepCounters = {
	dataIn: number;
	dataOut: number;
	periodicReceive: number;
	periodicExpect: number;
	periodicAbsent: number;
};

type PeriodicKind = "receive" | "expect" | "absent";

type PeriodicArms = {
	receive: Map<string, string>;
	expect: Map<string, string>;
	absent: Map<string, string>;
};

type ReferenceView = String & { isLast: boolean };

type View = {
	suite_class: string;
	module_prefix: string;
	use_virtual_time: boolean;
	has_config_override: boolean;
	has_can: boolean;
	config_override_json: string;
	tests: Array<{
		method: string;
		references: ReferenceView[];
		steps: StepView[];
	}>;
};

const OPERATOR_OF: Record<string, Operator> = {
	"=": "EQ",
	"!=": "NE",
	">": "GT",
	">=": "GE",
	"<": "LT",
	"<=": "LE",
	"~=": "NEAR",
};

// Stops generation.
// The message is shown as given.
function fail(message: string): never {
	throw new Error(message);
}

// Recognizes a JSON object.
// Excludes null and arrays, which are also objects in JavaScript.
function isPlainObject(value: any): value is Record<string, any> {
	return typeof value === "object" && value !== null && !Array.isArray(value);
}

// Recognizes a comparison operator.
// Used to tell a comparator apart from a data array.
function isComparatorOp(value: any): value is string {
	return typeof value === "string" && Object.hasOwn(OPERATOR_OF, value);
}

// Builds the fixture or test name.
// Strips accents, Pascal-cases each word, and does not check the result.
function toCppName(label: string, where: string): string {
	const parts = label
		.normalize("NFD")
		.replace(/\p{M}/gu, "")
		.split(/[^A-Za-z0-9]+/)
		.filter((part) => part.length > 0);
	if (parts.length === 0) fail(`${where} vide`);
	return parts.map((part) => part.charAt(0).toUpperCase() + part.slice(1).toLowerCase()).join("");
}

const MODULE_PREFIX = "core";

// Writes a C++ string literal.
// Escapes backslash, quote, newline, carriage return, and tab.
function cppString(value: string, where: string): string {
	let out = '"';
	for (const ch of value) {
		switch (ch) {
			case "\\":
				out += "\\\\";
				break;
			case '"':
				out += '\\"';
				break;
			case "\n":
				out += "\\n";
				break;
			case "\r":
				out += "\\r";
				break;
			case "\t":
				out += "\\t";
				break;
			default:
				if (ch < " ") fail(`${where}: caractère de contrôle dans une chaîne`);
				out += ch;
		}
	}
	return `${out}"`;
}

// Writes the inside of a C++ string literal.
// The surrounding quotes are added by the template.
function cppStringContents(value: string, where: string): string {
	return cppString(value, where).slice(1, -1);
}

// Converts a JSON scalar into a C++ token.
// When enumType is set, a string becomes core::TypeEnum::Value.
function cppToken(value: any, where: string, enumType: string | undefined): { value: string; isEnum: boolean } {
	if (typeof value === "string") {
		if (enumType !== undefined) return { value: `${MODULE_PREFIX}::${enumType}::${value}`, isEnum: true };
		return { value: cppString(value, where), isEnum: false };
	}
	if (typeof value === "number") {
		if (!Number.isFinite(value)) fail(`${where}: nombre invalide`);
		return { value: String(value), isEnum: false };
	}
	if (typeof value === "boolean") return { value: value ? "true" : "false", isEnum: false };
	if (value === null) fail(`${where}: null n'est pas représentable en C++`);
	fail(`${where}: valeur invalide`);
}

// Resolves the enum type of a field path.
// An exact key wins. Otherwise each numeric segment becomes *.
function enumFor(fieldPath: string, enumFieldMap: Record<string, string>): string | undefined {
	const exact = enumFieldMap[fieldPath];
	if (exact !== undefined) return exact;
	const starred = fieldPath
		.split(".")
		.map((segment) => (/^\d+$/.test(segment) ? "*" : segment))
		.join(".");
	return enumFieldMap[starred];
}

// Turns a logical path into a C++ member expression.
// Numeric segments become subscripts: limits.0.level is limits[0].level.
function cppMemberPath(fieldPath: string): string {
	return fieldPath
		.split(".")
		.map((segment) => (/^\d+$/.test(segment) ? `[${segment}]` : segment))
		.join(".")
		.replace(/\.\[/g, "[");
}

// Equality of a number whose literal contains '.' uses EXPECT_FLOAT_EQ.
// An integer, a string, or any other scalar stays EXPECT_EQ.
function eqOperator(value: any): Operator {
	if (typeof value === "number" && String(value).includes(".")) return "FLOAT_EQ";
	return "EQ";
}

// Reads a scalar leaf or a comparison operator.
// The enum type comes from the logical path. ~= keeps its threshold.
function readLeaf(fieldPath: string, value: any, enumFieldMap: Record<string, string>, where: string): Omit<FieldView, "path" | "lhs" | "is_resize" | "is_size"> {
	const enumType = enumFor(fieldPath, enumFieldMap);
	if (Array.isArray(value)) {
		const op = value[0];
		if (!isComparatorOp(op)) fail(`${where}: tableau inattendu`);
		const operator = OPERATOR_OF[op]!;
		if (op === "~=") {
			if (value.length !== 3) fail(`${where}: ~= attend une valeur et un seuil`);
			const threshold = value[2];
			if (typeof threshold !== "number" || !Number.isFinite(threshold) || threshold < 0) {
				fail(`${where}: le seuil de ~= doit être positif ou nul`);
			}
			const expected = cppToken(value[1], where, enumType);
			const integerNear = !expected.isEnum && Number.isInteger(value[1]) && Number.isInteger(threshold);
			return { value: expected.value, isEnum: expected.isEnum, operator, epsilon: String(threshold), integer_near: integerNear };
		}
		if (value.length !== 2) fail(`${where}: ${op} attend une valeur`);
		const token = cppToken(value[1], where, enumType);
		return { value: token.value, isEnum: token.isEnum, operator: operator === "EQ" ? eqOperator(value[1]) : operator, epsilon: "", integer_near: false };
	}
	const token = cppToken(value, where, enumType);
	return { value: token.value, isEnum: token.isEnum, operator: eqOperator(value), epsilon: "", integer_near: false };
}

// Builds a FieldView for a leaf or a comparator.
// The stored path is the C++ member expression.
function toField(fieldPath: string, value: any, enumFieldMap: Record<string, string>, where: string): FieldView {
	return { path: cppMemberPath(fieldPath), lhs: "", ...readLeaf(fieldPath, value, enumFieldMap, where), is_resize: false, is_size: false };
}

// Writes one comparison as a boolean expression.
// ~= becomes ABS_DIFF(path, value) <= threshold.
function cppExpr(cppPath: string, leaf: Omit<FieldView, "path" | "lhs" | "is_resize" | "is_size">): string {
	switch (leaf.operator) {
		case "EQ":
		case "FLOAT_EQ":
			return `${cppPath} == ${leaf.value}`;
		case "NE":
			return `${cppPath} != ${leaf.value}`;
		case "GT":
			return `${cppPath} > ${leaf.value}`;
		case "GE":
			return `${cppPath} >= ${leaf.value}`;
		case "LT":
			return `${cppPath} < ${leaf.value}`;
		case "LE":
			return `${cppPath} <= ${leaf.value}`;
		case "NEAR":
			return `ABS_DIFF(${cppPath}, ${leaf.value}) <= ${leaf.epsilon}`;
	}
}

// Accesses a field of a vector element from the lambda parameter.
// The element path itself refers to item. A leading index stays a subscript.
function itemAccess(elementPath: string, fieldPath: string): string {
	if (fieldPath === elementPath) return "item";
	const member = cppMemberPath(fieldPath.slice(elementPath.length + 1));
	if (member.startsWith("[")) return `item${member}`;
	return `item.${member}`;
}

// Reads the elements of a nested equality list.
// A bare array or = is that list. A scalar comparator returns undefined.
// !=, contains and not_contains are rejected here.
function equalityElements(value: any, where: string): any[] | undefined {
	if (!Array.isArray(value)) return undefined;
	if (value.length === 0) return value;
	const kind = vectorKind(value, where);
	if (kind === "eq") return value[1];
	if (kind !== undefined) fail(`${where}: ${listOpName(kind)} n'est pas admis dans une liste`);
	if (!isComparatorOp(value[0])) return value;
	return undefined;
}

// Recognizes a list operator.
// = and != with a scalar stay leaf comparisons and return undefined.
function vectorKind(value: any, where: string): ListKind | undefined {
	if (!Array.isArray(value) || value.length === 0) return undefined;
	const op = value[0];
	if (op === "contains" || op === "not_contains") {
		if (value.length !== 2 || !Array.isArray(value[1])) fail(`${where}: ${op} attend un tableau`);
		return op;
	}
	if (op !== "=" && op !== "!=") return undefined;
	if (!Array.isArray(value[1])) return undefined;
	if (value.length !== 2) fail(`${where}: ${op} attend un tableau`);
	return op === "=" ? "eq" : "ne";
}

// Writes the operator name in an error.
function listOpName(kind: ListKind): string {
	if (kind === "eq") return "=";
	if (kind === "ne") return "!=";
	return kind;
}

// Maps a list check to the C++ macro that keeps one predicate per element.
function vectorCheck(kind: Exclude<ListKind, "eq">): VectorCheck {
	if (kind === "contains") return "CONTAINS";
	if (kind === "not_contains") return "NOT_CONTAINS";
	return "LIST_NE";
}

// Appends one ordered-equality value.
// An object walks its fields. A nested : or = list checks size and elements.
function appendEqualityLeaf(fields: FieldView[], value: any, fieldPath: string, enumFieldMap: Record<string, string>, where: string): void {
	if (isPlainObject(value)) {
		for (const [key, child] of Object.entries(value)) {
			if (key === "$comment") fail(`${where}: "$comment" n'est pas admis dans un objet imbriqué`);
			appendEqualityLeaf(fields, child, `${fieldPath}.${key}`, enumFieldMap, `${where}.${key}`);
		}
		return;
	}
	const elements = equalityElements(value, where);
	if (elements !== undefined) {
		appendListEquality(fields, fieldPath, elements, enumFieldMap, where);
		return;
	}
	fields.push(toField(fieldPath, value, enumFieldMap, where));
}

// Appends an ordered list equality as one fatal size check and one expect per leaf.
// An empty element object adds no leaf. An empty list checks the size alone.
function appendListEquality(fields: FieldView[], fieldPath: string, elements: any[], enumFieldMap: Record<string, string>, where: string): void {
	fields.push({
		path: `${cppMemberPath(fieldPath)}.size()`,
		value: String(elements.length),
		lhs: "",
		isEnum: false,
		operator: "EQ",
		epsilon: "",
		integer_near: false,
		is_resize: false,
		is_size: true,
	});
	elements.forEach((element, index) => {
		appendEqualityLeaf(fields, element, `${fieldPath}.${index}`, enumFieldMap, `${where}[${index}]`);
	});
}

// Builds one ordered-equality predicate, including nested : and = lists.
// An empty object adds no constraint. The size check stays.
function listEqualityExpr(elements: any[], fieldPath: string, elementPath: string, enumFieldMap: Record<string, string>, where: string): string {
	const sizeAccess = fieldPath === elementPath ? "item.size()" : `${itemAccess(elementPath, fieldPath)}.size()`;
	const parts = [`${sizeAccess} == ${elements.length}`];
	elements.forEach((element, index) => {
		const expr = valueExpr(element, `${fieldPath}.${index}`, elementPath, enumFieldMap, `${where}[${index}]`);
		if (expr !== "true") parts.push(expr);
	});
	return parts.join(" && ");
}

// Builds the predicate of one value reached from a vector element.
// An object is the conjunction of its fields. A : or = list is an ordered equality.
function valueExpr(value: any, fieldPath: string, elementPath: string, enumFieldMap: Record<string, string>, where: string): string {
	if (isPlainObject(value)) {
		const parts: string[] = [];
		for (const [key, child] of Object.entries(value)) {
			if (key === "$comment") fail(`${where}: "$comment" n'est pas admis dans un objet imbriqué`);
			const childPath = `${fieldPath}.${key}`;
			const childWhere = `${where}.${key}`;
			const expr = valueExpr(child, childPath, elementPath, enumFieldMap, childWhere);
			if (expr !== "true") parts.push(expr);
		}
		return parts.length === 0 ? "true" : parts.join(" && ");
	}
	const elements = equalityElements(value, where);
	if (elements !== undefined) return listEqualityExpr(elements, fieldPath, elementPath, enumFieldMap, where);
	return cppExpr(itemAccess(elementPath, fieldPath), readLeaf(fieldPath, value, enumFieldMap, where));
}

// Builds the predicate of one vector element.
function elementExpr(element: any, elementPath: string, enumFieldMap: Record<string, string>, where: string): string {
	return valueExpr(element, elementPath, elementPath, enumFieldMap, where);
}

// Reads $comment on the root data object.
// Splits lines, rejects control characters, and keeps a trailing backslash from joining the next line.
function commentLines(value: any, where: string): string[] {
	if (!isPlainObject(value) || !Object.hasOwn(value, "$comment")) return [];
	const comment = value["$comment"];
	if (typeof comment !== "string") fail(`${where}: "$comment" doit être une chaîne`);
	return comment.split(/\r\n|\n|\r/).map((line) => {
		for (const ch of line) {
			if (ch < " ") fail(`${where}: caractère de contrôle dans "$comment"`);
		}
		return line.endsWith("\\") ? `${line} ` : line;
	});
}

// Walks the data object of a receive or an expect_send.
// assign is true for receive: a JSON array is a vector of exact values, nested the same way.
// In expect_send, a bare array is an ordered equality.
// Skips a root $comment. A $comment inside a nested object is an error.
function collectFields(value: any, enumFieldMap: Record<string, string>, where: string, assign: boolean): { fields: FieldView[]; vectors: VectorView[] } {
	if (!isPlainObject(value)) fail(`${where}: objet attendu`);
	const fields: FieldView[] = [];
	const vectors: VectorView[] = [];
	// Writes one receive list: resize, then each exact element. A nested list repeats this.
	function appendReceiveList(fieldPath: string, elements: any[], listWhere: string): void {
		fields.push({
			path: cppMemberPath(fieldPath),
			value: String(elements.length),
			lhs: "",
			isEnum: false,
			operator: "EQ",
			epsilon: "",
			integer_near: false,
			is_resize: true,
			is_size: false,
		});
		elements.forEach((element: any, index: number) => {
			const elementPath = `${fieldPath}.${index}`;
			const elementWhere = `${listWhere}[${index}]`;
			if (isPlainObject(element)) {
				walk(element, elementPath, true);
				return;
			}
			if (Array.isArray(element)) {
				if (element.length > 0 && (vectorKind(element, elementWhere) !== undefined || isComparatorOp(element[0]))) {
					fail(`${elementWhere}: valeur exacte attendue`);
				}
				appendReceiveList(elementPath, element, elementWhere);
				return;
			}
			fields.push(toField(elementPath, element, enumFieldMap, elementWhere));
		});
	}
	function walk(node: Record<string, any>, prefix: string, inVector: boolean): void {
		for (const [key, child] of Object.entries(node)) {
			if (key === "$comment") {
				if (prefix.length > 0) fail(`${where}: "$comment" n'est pas admis dans un objet imbriqué`);
				if (typeof child !== "string") fail(`${where}: "$comment" doit être une chaîne`);
				continue;
			}
			const fieldPath = prefix.length === 0 ? key : `${prefix}.${key}`;
			const fieldWhere = `${where}: "${fieldPath}"`;
			if (isPlainObject(child)) {
				walk(child, fieldPath, inVector);
				continue;
			}
			if (Array.isArray(child)) {
				const kind = vectorKind(child, fieldWhere);
				if (kind !== undefined) {
					if (assign) fail(`${fieldWhere}: ${listOpName(kind)} n'est pas admis dans un receive`);
					if (kind === "eq") {
						appendListEquality(fields, fieldPath, child[1], enumFieldMap, fieldWhere);
						continue;
					}
					const elements = child[1] as any[];
					vectors.push({
						path: cppMemberPath(fieldPath),
						check: vectorCheck(kind),
						elements: elements.map((element, index) => ({
							expr: elementExpr(element, `${fieldPath}.${index}`, enumFieldMap, `${fieldWhere}[${index}]`),
						})),
					});
					continue;
				}
				if (!isComparatorOp(child[0])) {
					if (!assign) {
						appendListEquality(fields, fieldPath, child, enumFieldMap, fieldWhere);
						continue;
					}
					appendReceiveList(fieldPath, child, fieldWhere);
					continue;
				}
				if (inVector) fail(`${fieldWhere}: valeur exacte attendue`);
			}
			fields.push(toField(fieldPath, child, enumFieldMap, fieldWhere));
		}
	}
	walk(value, "", false);
	return { fields, vectors };
}

// Validates a step and keeps its payload as any.
// Checks the keyword and the argument count, not the shape of the data.
function asStep(value: any, where: string): Step {
	if (!Array.isArray(value) || value.length === 0) fail(`${where}: étape invalide`);
	const op = value[0];
	if (typeof op !== "string") fail(`${where}: mot-clé inconnu`);
	if (op === "reset_expect") {
		if (value.length !== 1) fail(`${where}: reset_expect n'attend aucun argument`);
		return ["reset_expect"];
	}
	if (op === "sleep_ms") {
		if (value.length !== 2 || typeof value[1] !== "number" || !Number.isFinite(value[1])) fail(`${where}: sleep_ms attend un nombre`);
		return ["sleep_ms", value[1]];
	}
	if (op === "expect_not_send") {
		if ((value.length !== 2 && value.length !== 3) || typeof value[1] !== "string") fail(`${where}: expect_not_send attend un topic`);
		if (value.length === 2) return ["expect_not_send", value[1]];
		return ["expect_not_send", value[1], value[2]];
	}
	if (op === "receive") {
		if (value.length !== 3 || typeof value[1] !== "string") fail(`${where}: receive attend un topic et des données`);
		return ["receive", value[1], value[2]];
	}
	if (op === "expect_send") {
		if (value.length !== 3 || typeof value[1] !== "string") fail(`${where}: expect_send attend un topic et une attente`);
		return ["expect_send", value[1], value[2]];
	}
	if (op === "periodic_receive" || op === "periodic_expect_send") {
		if ((value.length !== 3 && value.length !== 4) || typeof value[2] !== "string") {
			fail(`${where}: ${op} attend une période, un topic et des données`);
		}
		const period = asPeriod(value[1], where, op);
		if (value.length === 3) {
			if (period !== "stop") fail(`${where}: ${op} attend une période, un topic et des données`);
			return [op, "stop", value[2]];
		}
		if (period === "stop") return [op, "stop", value[2], value[3]];
		return [op, period, value[2], value[3]];
	}
	if (op === "periodic_expect_not_send") {
		if ((value.length !== 3 && value.length !== 4) || typeof value[2] !== "string") {
			fail(`${where}: periodic_expect_not_send attend une période et un topic`);
		}
		const period = asPeriod(value[1], where, op);
		if (value.length === 3) {
			if (period === "stop") return [op, "stop", value[2]];
			return [op, period, value[2]];
		}
		if (period === "stop") return [op, "stop", value[2], value[3]];
		return [op, period, value[2], value[3]];
	}
	fail(`${where}: mot-clé inconnu "${op}"`);
}

// Reads the period of a periodic step.
// "stop" is the only accepted string. Any other value must be a positive integer.
function asPeriod(value: any, where: string, keyword: string): number | "stop" {
	if (value === "stop") return "stop";
	if (typeof value !== "number" || !Number.isInteger(value) || value <= 0) {
		fail(`${where}: ${keyword} attend une période entière strictement positive ou "stop"`);
	}
	return value;
}

// Reads the optional references of one test.
// A missing field is an empty list. Each entry must be a string.
function asReferences(value: Record<string, any>, where: string): string[] {
	if (!Object.hasOwn(value, "references")) return [];
	if (!Array.isArray(value.references)) fail(`${where}: "references" doit être une liste de chaînes`);
	const references: string[] = [];
	for (const item of value.references) {
		if (typeof item !== "string") fail(`${where}: "references" doit être une liste de chaînes`);
		references.push(item);
	}
	return references;
}

// Validates one entry of tests.
// Requires name and steps, then validates each step.
function asTest(value: any, index: number): JsonTest {
	const where = `tests[${index}]`;
	if (!isPlainObject(value)) fail(`${where}: objet attendu`);
	if (typeof value.name !== "string") fail(`${where}: champ "name" manquant`);
	if (!Array.isArray(value.steps)) fail(`${where}: champ "steps" manquant`);
	const name = value.name;
	return {
		name,
		references: asReferences(value, where),
		steps: value.steps.map((step: any, stepIndex: number) => asStep(step, `test "${name}", étape ${stepIndex + 1}`)),
	};
}

// Validates the document root.
// Requires name, use_virtual_time, and tests. config_override is an optional object.
export function asSuite(value: any): JsonTestSuite {
	if (!isPlainObject(value)) fail("la suite doit être un objet");
	if (typeof value.name !== "string") fail('champ "name" manquant');
	if (typeof value.use_virtual_time !== "boolean") fail('champ "use_virtual_time" manquant');
	if (!Array.isArray(value.tests)) fail('champ "tests" manquant');
	let config_override: Record<string, any> | undefined;
	if (Object.hasOwn(value, "config_override")) {
		if (!isPlainObject(value.config_override)) fail('champ "config_override" : objet attendu');
		config_override = value.config_override;
	}
	return {
		name: value.name,
		use_virtual_time: value.use_virtual_time,
		config_override,
		tests: value.tests.map((test: any, index: number) => asTest(test, index)),
	};
}

// Reads the type catalog.
// Each entry has topicList and enumFieldMap. isCan is optional and means false when absent.
export function asTypeCatalog(value: any): TypeCatalog {
	if (!isPlainObject(value)) fail("types.json: objet attendu");
	const catalog: TypeCatalog = {};
	for (const [typeName, info] of Object.entries(value)) {
		if (!isPlainObject(info)) fail(`types.json: "${typeName}" doit être un objet`);
		if (!Array.isArray(info.topicList) || info.topicList.some((topic: any) => typeof topic !== "string")) {
			fail(`types.json: "${typeName}".topicList doit être une liste de chaînes`);
		}
		if (!isPlainObject(info.enumFieldMap)) fail(`types.json: "${typeName}".enumFieldMap doit être un objet`);
		let isCan = false;
		if (Object.hasOwn(info, "isCan")) {
			if (typeof info.isCan !== "boolean") fail(`types.json: "${typeName}".isCan doit être un booléen`);
			isCan = info.isCan;
		}
		const enumFieldMap: Record<string, string> = {};
		for (const [fieldPath, enumType] of Object.entries(info.enumFieldMap)) {
			if (typeof enumType !== "string" || !isEnumKey(fieldPath)) fail(`types.json: enum de "${typeName}.${fieldPath}" invalide`);
			enumFieldMap[fieldPath] = enumType;
		}
		catalog[typeName] = { topicList: info.topicList, enumFieldMap, isCan };
	}
	return catalog;
}

// Checks an enumFieldMap key.
// Each segment is an identifier, an index, or *.
function isEnumKey(fieldPath: string): boolean {
	if (fieldPath.length === 0) return false;
	return fieldPath.split(".").every((segment) => segment === "*" || /^\d+$/.test(segment) || /^[A-Za-z_][A-Za-z0-9_]*$/.test(segment));
}

// Resolves a topic to its message type.
// Finds the entry whose topicList contains that topic.
function typeForTopic(catalog: TypeCatalog, topic: string, where: string): TypeInfo & { typeName: string } {
	for (const [typeName, info] of Object.entries(catalog)) {
		if (info.topicList.includes(topic)) return { typeName, ...info };
	}
	fail(`${where}: topic inconnu "${topic}"`);
}

// Formats one JSON token for the source comment.
// Keeps strings quoted and arrays in their written order.
function formatToken(value: any, where: string): string {
	if (typeof value === "string") return JSON.stringify(value);
	if (typeof value === "number") {
		if (!Number.isFinite(value)) fail(`${where}: nombre fini attendu`);
		return String(value);
	}
	if (Array.isArray(value)) return `[${value.map((item) => formatToken(item, where)).join(", ")}]`;
	fail(`${where}: valeur invalide dans le commentaire`);
}

// Restores the object as a single comment line.
// The field order is the order given, and $comment is left out.
function sourceComment(entries: Array<[string, any]>, where: string): string {
	const body = entries.map(([key, value]) => `${JSON.stringify(key)}: ${formatToken(value, where)}`).join(", ");
	const line = `{ ${body} }`;
	return line.endsWith("\\") ? `${line} ` : line;
}

// Checks a start bit.
// It must land inside a 64-bit word.
function asStart(value: any, where: string): number {
	if (typeof value !== "number" || !Number.isInteger(value) || value < 0 || value > 63) {
		fail(`${where}: "start_bit" doit être un entier entre 0 et 63`);
	}
	return value;
}

// Writes an integer as a C++ literal.
// A value past 32-bit int gets an ULL suffix.
function intLiteral(value: number): string {
	return value > 2147483647 ? `${value}ULL` : String(value);
}

// Checks a PGN enumerator name.
// The generator does not look the name up: it is emitted as T_PgnType.
function asPgnName(value: any, where: string): string {
	if (typeof value !== "string" || !/^[A-Za-z_][A-Za-z0-9_]*$/.test(value)) {
		fail(`${where}: "pgn" doit être un nom d'énumérateur`);
	}
	return value;
}

// Writes the C++ enumerator.
function pgnExpr(name: string): string {
	return `${MODULE_PREFIX}::T_PgnType::${name}`;
}

type CanData = { literal: string; bits: string | undefined; number: number | undefined; integral: boolean };

// Checks CAN data.
// Spaces in a bit string are ignored. An integer stays integral. Any other finite number stays floating.
function asData(value: any, where: string): CanData {
	if (typeof value === "string") {
		const bits = value.replace(/ /g, "");
		if (!/^[01]+$/.test(bits)) fail(`${where}: "data" doit être une chaîne de 0, de 1 et d'espaces`);
		return { literal: cppString(bits, where), bits, number: undefined, integral: true };
	}
	if (typeof value !== "number" || !Number.isFinite(value)) {
		fail(`${where}: "data" doit être un nombre ou une chaîne de 0, de 1 et d'espaces`);
	}
	if (Number.isInteger(value)) {
		if (!Number.isSafeInteger(value) || value < 0) {
			fail(`${where}: "data" doit être un entier de 0 à 9007199254740991 ou une chaîne de 0, de 1 et d'espaces`);
		}
		return { literal: intLiteral(value), bits: undefined, number: value, integral: true };
	}
	return { literal: String(value), bits: undefined, number: value, integral: false };
}

// Checks a bit width.
// It must fit in the 64-bit word.
function asBitCount(value: any, where: string): number {
	if (typeof value !== "number" || !Number.isInteger(value) || value < 1 || value > 64) {
		fail(`${where}: "bit_count" doit être un entier entre 1 et 64`);
	}
	return value;
}

// Resolves the window width.
// A missing width uses the bit-string length. A number then requires bit_count.
function signalWidth(value: Record<string, any>, data: CanData, start: number, where: string, dataWhere: string): number {
	let width: number;
	if (Object.hasOwn(value, "bit_count")) {
		width = asBitCount(value.bit_count, where);
		if (data.bits !== undefined && data.bits.length > width) fail(`${dataWhere}: "data" dépasse "bit_count"`);
		if (data.integral && data.number !== undefined && data.number >= 2 ** width) fail(`${dataWhere}: "data" ne tient pas dans "bit_count"`);
	} else if (data.bits !== undefined) {
		width = data.bits.length;
	} else {
		fail(`${where}: "bit_count" est requis quand "data" est un nombre`);
	}
	if (start + width > 64) fail(`${dataWhere}: "data" dépasse les bits restants`);
	return width;
}

// Checks a ~= threshold for an integer field.
// The threshold is a non-negative integer.
function asEpsilon(value: any, where: string): number {
	if (typeof value !== "number" || !Number.isInteger(value) || value < 0) {
		fail(`${where}: le seuil de ~= doit être un entier positif ou nul`);
	}
	return value;
}

// Reads a plain value or a comparator.
// A scalar becomes equality. ~= keeps its threshold.
function asCompared(value: any, where: string): { operator: Operator; raw: any; epsilon: number | undefined } {
	if (!Array.isArray(value)) return { operator: "EQ", raw: value, epsilon: undefined };
	const op = value[0];
	if (!isComparatorOp(op)) fail(`${where}: tableau inattendu`);
	if (op === "~=") {
		if (value.length !== 3) fail(`${where}: ~= attend une valeur et un seuil`);
		return { operator: "NEAR", raw: value[1], epsilon: asEpsilon(value[2], where) };
	}
	if (value.length !== 2) fail(`${where}: ${op} attend une valeur`);
	return { operator: OPERATOR_OF[op]!, raw: value[1], epsilon: undefined };
}

// Rejects keys other than those listed, plus $comment.
// A misplaced field is reported with the step location.
function allowKeys(value: Record<string, any>, keys: string[], where: string): void {
	for (const key of Object.keys(value)) {
		if (key === "$comment") continue;
		if (!keys.includes(key)) fail(`${where}: champ "${key}" inattendu`);
	}
}

// Writes an integer threshold for a CAN word.
function epsilonLiteral(value: number): string {
	return `${value}ULL`;
}

// Checks a finite scale number.
// resolution is the divisor, so zero is rejected. offset may be zero.
function asScale(value: any, name: string, where: string): number {
	if (typeof value !== "number" || !Number.isFinite(value)) fail(`${where}: "${name}" doit être un nombre`);
	if (name === "resolution" && value === 0) fail(`${where}: "resolution" doit être différent de 0`);
	return value;
}

// Reads resolution and offset.
// A missing field becomes 1 or 0.
function readScale(value: Record<string, any>, where: string): { resolution: number; offset: number } {
	return {
		resolution: Object.hasOwn(value, "resolution") ? asScale(value.resolution, "resolution", where) : 1,
		offset: Object.hasOwn(value, "offset") ? asScale(value.offset, "offset", where) : 0,
	};
}

// Rejects placement fields when data is absent.
// start_bit, bit_count, resolution, and offset need data.
function refuseWithoutData(value: Record<string, any>, where: string): void {
	for (const key of ["start_bit", "bit_count", "resolution", "offset"]) {
		if (Object.hasOwn(value, key)) fail(`${where}: "${key}" exige "data"`);
	}
}

// Appends resolution and offset when they are not the defaults.
// Offset alone still passes 1 so it stays the last argument.
function scaleArgs(resolution: number, offset: number): string[] {
	const args: string[] = [];
	if (resolution !== 1 || offset !== 0) args.push(String(resolution));
	if (offset !== 0) args.push(String(offset));
	return args;
}

// Builds a from_can call that places a bit string or an unscaled integer.
// Default resolution and offset are left out.
function fromCanCall(literal: string, start: number, resolution: number, offset: number): string {
	const args = [literal, String(start), ...scaleArgs(resolution, offset)];
	return `utils::test::from_can(${args.join(", ")})`;
}

// Builds the double from_can call. resolution is required by that overload.
function fromCanNumber(literal: string, resolution: number, offset: number): string {
	const args = [literal, String(resolution)];
	if (offset !== 0) args.push(String(offset));
	return `utils::test::from_can(${args.join(", ")})`;
}

// Stores a scaled number into the uint64 field. The cast is here, where the type is known.
function fromCanStore(literal: string, start: number, resolution: number, offset: number): string {
	return `static_cast<uint64_t>(std::llround(${fromCanNumber(literal, resolution, offset)})) << ${start}`;
}

// Builds a masked_from_can call that reads the signal back out of the word.
function fromCanExtract(varName: string, start: number, width: number, resolution: number, offset: number): string {
	const args = [`${varName}->data`, String(start), String(width), ...scaleArgs(resolution, offset)];
	return `utils::test::masked_from_can(${args.join(", ")})`;
}

// Reads a scaled number as a double. The window is not shifted and not rounded.
function fromCanExtractFloat(varName: string, start: number, width: number, resolution: number, offset: number): string {
	const args = [`${varName}->data`, String(start), String(width), String(resolution)];
	if (offset !== 0) args.push(String(offset));
	return `utils::test::masked_from_can<double>(${args.join(", ")})`;
}

const CAN_FIELDS = ["pgn", "start_bit", "bit_count", "data", "resolution", "offset"];

// Lists the CAN fields for the source comment.
// Placement fields appear only when data is written.
function signalComment(value: Record<string, any>): Array<[string, any]> {
	const entries: Array<[string, any]> = [["pgn", value.pgn]];
	if (!Object.hasOwn(value, "data")) return entries;
	entries.push(["start_bit", value.start_bit]);
	if (Object.hasOwn(value, "bit_count")) entries.push(["bit_count", value.bit_count]);
	entries.push(["data", value.data]);
	if (Object.hasOwn(value, "resolution")) entries.push(["resolution", value.resolution]);
	if (Object.hasOwn(value, "offset")) entries.push(["offset", value.offset]);
	return entries;
}

// Reads start_bit, the signal, and its width.
// The width is checked even when the generated call does not print it.
function readSignal(
	value: Record<string, any>,
	raw: any,
	where: string,
	dataWhere: string,
): { literal: string; start: number; width: number; resolution: number; offset: number; floating: boolean } {
	if (!Object.hasOwn(value, "start_bit")) fail(`${where}: "start_bit" est requis`);
	const start = asStart(value.start_bit, where);
	const data = asData(raw, dataWhere);
	const width = signalWidth(value, data, start, where, dataWhere);
	const scale = readScale(value, where);
	const floating = data.bits === undefined && (!data.integral || scale.resolution !== 1 || scale.offset !== 0);
	return { literal: data.literal, start, width, resolution: scale.resolution, offset: scale.offset, floating };
}

// Accepts one CAN object or a non-empty list of those objects.
// A single object keeps the step location. A list element is numbered from 0.
function canItems(value: any, where: string): Array<{ item: any; where: string }> {
	if (isPlainObject(value)) return [{ item: value, where }];
	if (!Array.isArray(value)) fail(`${where}: objet ou liste attendu`);
	if (value.length === 0) fail(`${where}: liste CAN vide`);
	return value.map((item, index) => {
		const itemWhere = `${where}[${index}]`;
		if (!isPlainObject(item)) fail(`${itemWhere}: objet attendu`);
		return { item, where: itemWhere };
	});
}

// Rejects two receive windows that share a bit.
// expect_send may still check overlapping windows on its own.
function refuseOverlap(windows: Array<{ start: number; width: number }>, where: string): void {
	for (let i = 0; i < windows.length; i++) {
		const left = windows[i]!;
		for (let j = i + 1; j < windows.length; j++) {
			const right = windows[j]!;
			if (left.start < right.start + right.width && right.start < left.start + left.width) {
				fail(`${where}: fenêtres CAN qui se chevauchent`);
			}
		}
	}
}

// Wraps a stored shift so | keeps the whole placement.
// A from_can call stays as written.
function orTerm(expr: string): string {
	return expr.includes(" << ") ? `(${expr})` : expr;
}

// Reads one receive object.
// Operators are rejected: a receive assigns exact values.
function receiveOne(
	value: Record<string, any>,
	where: string,
): { pgn: string; data: string; start: number; width: number; source: string; comments: string[] } {
	allowKeys(value, CAN_FIELDS, where);
	if (!Object.hasOwn(value, "pgn")) fail(`${where}: "pgn" est requis`);
	const pgn = asPgnName(value.pgn, where);
	let data = "";
	let start = 0;
	let width = 0;
	if (!Object.hasOwn(value, "data")) {
		refuseWithoutData(value, where);
	} else {
		const signal = readSignal(value, value.data, where, where);
		start = signal.start;
		width = signal.width;
		data = signal.floating
			? fromCanStore(signal.literal, signal.start, signal.resolution, signal.offset)
			: fromCanCall(signal.literal, signal.start, signal.resolution, signal.offset);
	}
	return {
		pgn,
		data,
		start,
		width,
		source: sourceComment(signalComment(value), where),
		comments: commentLines(value, where),
	};
}

// Reads pgn and optional data for a receive.
// A list names the same pgn. data is the bitwise OR of each written window.
function receivePayload(value: any, where: string): { pgn: string; data: string; source: string[]; comments: string[] } {
	const items = canItems(value, where);
	const comments: string[] = [];
	const source: string[] = [];
	const parts: string[] = [];
	const windows: Array<{ start: number; width: number }> = [];
	let pgn: string | undefined;
	for (const entry of items) {
		const parsed = receiveOne(entry.item, entry.where);
		if (pgn === undefined) pgn = parsed.pgn;
		else if (parsed.pgn !== pgn) fail(`${entry.where}: "pgn" doit être le même pour tous les éléments`);
		comments.push(...parsed.comments);
		source.push(parsed.source);
		if (parsed.data !== "") {
			parts.push(parsed.data);
			windows.push({ start: parsed.start, width: parsed.width });
		}
	}
	refuseOverlap(windows, where);
	const data = parts.length <= 1 ? (parts[0] ?? "") : parts.map(orTerm).join(" | ");
	return { pgn: pgn!, data, source, comments };
}

// Builds the pgn comparison of one expect_send object.
function pgnField(pgn: string, operator: Operator, epsilon: number | undefined): FieldView {
	return {
		path: "pgn",
		value: pgnExpr(pgn),
		lhs: "",
		isEnum: true,
		operator,
		epsilon: epsilon === undefined ? "" : String(epsilon),
		integer_near: false,
		is_resize: false,
		is_size: false,
	};
}

// Reads one expect_send object.
// pgn and data may be comparators; data is checked only when it is written.
function expectOne(
	value: Record<string, any>,
	varName: string,
	where: string,
): { pgn: string; pgnView: FieldView; dataView: FieldView | undefined; source: string; comments: string[] } {
	allowKeys(value, CAN_FIELDS, where);
	if (!Object.hasOwn(value, "pgn")) fail(`${where}: "pgn" est requis`);
	const pgnCmp = asCompared(value.pgn, `${where}: "pgn"`);
	const pgn = asPgnName(pgnCmp.raw, `${where}: "pgn"`);
	let dataView: FieldView | undefined;
	if (!Object.hasOwn(value, "data")) {
		refuseWithoutData(value, where);
	} else {
		const dataCmp = asCompared(value.data, `${where}: "data"`);
		const signal = readSignal(value, dataCmp.raw, where, `${where}: "data"`);
		const floating = signal.floating;
		dataView = {
			path: "data",
			value: floating
				? fromCanNumber(signal.literal, signal.resolution, signal.offset)
				: fromCanCall(signal.literal, signal.start, signal.resolution, signal.offset),
			lhs: floating
				? fromCanExtractFloat(varName, signal.start, signal.width, signal.resolution, signal.offset)
				: fromCanExtract(varName, signal.start, signal.width, signal.resolution, signal.offset),
			isEnum: false,
			operator: floating && dataCmp.operator === "EQ" ? "FLOAT_EQ" : dataCmp.operator,
			epsilon: dataCmp.epsilon === undefined ? "" : floating ? String(dataCmp.epsilon) : epsilonLiteral(dataCmp.epsilon),
			integer_near: dataCmp.epsilon !== undefined && !floating,
			is_resize: false,
			is_size: false,
		};
	}
	return {
		pgn,
		pgnView: pgnField(pgn, pgnCmp.operator, pgnCmp.epsilon),
		dataView,
		source: sourceComment(signalComment(value), where),
		comments: commentLines(value, where),
	};
}

// Reads an expect_send object or list.
// The pgn is compared once. Each element that writes data adds its own window check.
function expectPayload(value: any, varName: string, where: string): { pgn: string; fields: FieldView[]; source: string[]; comments: string[] } {
	const items = canItems(value, where);
	const comments: string[] = [];
	const source: string[] = [];
	const fields: FieldView[] = [];
	let pgn: string | undefined;
	for (const entry of items) {
		const parsed = expectOne(entry.item, varName, entry.where);
		if (pgn === undefined) {
			pgn = parsed.pgn;
			fields.push(parsed.pgnView);
		} else if (parsed.pgn !== pgn) {
			fail(`${entry.where}: "pgn" doit être le même pour tous les éléments`);
		}
		comments.push(...parsed.comments);
		source.push(parsed.source);
		if (parsed.dataView !== undefined) fields.push(parsed.dataView);
	}
	return { pgn: pgn!, fields, source, comments };
}

// Reads an expect_not_send object.
// Only the pgn is used to build the key.
function absentPayload(value: any, where: string): { pgn: string; source: string[]; comments: string[] } {
	if (!isPlainObject(value)) fail(`${where}: objet attendu`);
	allowKeys(value, ["pgn"], where);
	if (!Object.hasOwn(value, "pgn")) fail(`${where}: "pgn" est requis`);
	const pgn = asPgnName(value.pgn, where);
	return {
		pgn,
		source: [sourceComment([["pgn", value.pgn]], where)],
		comments: commentLines(value, where),
	};
}

// Builds an empty CAN view.
// Every string is blank so unused Mustache sections stay hidden.
function emptyCan(): CanView {
	return {
		topic_with_slash: "",
		pgn: "",
		data: "",
		pgn_text: "",
		source_comment: [],
	};
}

// Builds the CAN view for a receive.
// pgn is exact. data stays empty when it is absent.
function canReceive(value: any, where: string): { can: CanView; comments: string[] } {
	const payload = receivePayload(value, where);
	return {
		can: {
			...emptyCan(),
			pgn: pgnExpr(payload.pgn),
			data: payload.data,
			source_comment: payload.source,
		},
		comments: payload.comments,
	};
}

// Builds the CAN view for an expect_send.
// The topic always gains a trailing slash for the VariantMap key.
function canExpect(topic: string, value: any, varName: string, where: string): { can: CanView; comments: string[]; fields: FieldView[] } {
	const payload = expectPayload(value, varName, where);
	return {
		can: {
			...emptyCan(),
			topic_with_slash: cppString(`${topic}/`, where),
			pgn: pgnExpr(payload.pgn),
			pgn_text: cppStringContents(payload.pgn, where),
			source_comment: payload.source,
		},
		comments: payload.comments,
		fields: payload.fields,
	};
}

// Builds the CAN view for an expect_not_send.
// Only the pgn selects the key. No field comparisons are emitted.
function canAbsent(topic: string, value: any, where: string): { can: CanView; comments: string[] } {
	const payload = absentPayload(value, where);
	return {
		can: {
			...emptyCan(),
			topic_with_slash: cppString(`${topic}/`, where),
			pgn: pgnExpr(payload.pgn),
			pgn_text: cppStringContents(payload.pgn, where),
			source_comment: payload.source,
		},
		comments: payload.comments,
	};
}

// Prepares a step view whose Mustache sections are false.
// blank_before is the only flag already decided.
function emptyStep(blankBeforeStep: boolean): StepView {
	return {
		blank_before: blankBeforeStep,
		is_reset: false,
		is_sleep: false,
		is_receive: false,
		is_periodic_receive: false,
		is_expect_send: false,
		is_periodic_expect_send: false,
		is_expect_not_send: false,
		is_periodic_expect_not_send: false,
		is_stop: false,
		is_can: false,
		ms: "",
		handle_name: "",
		replaced_handle: "",
		type_name: "",
		topic_pascal: "",
		var_name: "",
		topic_key: "",
		comment_lines: [],
		fields: [],
		vectors: [],
		can: emptyCan(),
	};
}

// Decides whether a blank line precedes the step.
// It is omitted for the first step, and when expect_not_send immediately follows reset_expect.
function blankBefore(steps: Step[], index: number): boolean {
	if (index === 0) return false;
	const prev = steps[index - 1];
	const cur = steps[index];
	if (prev?.[0] === "reset_expect" && cur?.[0] === "expect_not_send") return false;
	return true;
}

// Fills the receive payload of a step view.
// A CAN topic calls from_can. Any other topic walks fields as exact values.
function applyReceive(view: StepView, topic: string, data: any, counters: StepCounters, catalog: TypeCatalog, where: string): void {
	const info = typeForTopic(catalog, topic, where);
	view.type_name = info.typeName;
	view.topic_pascal = toCppName(topic, where);
	view.var_name = `data_in_${++counters.dataIn}`;
	if (info.isCan) {
		const built = canReceive(data, where);
		view.is_can = true;
		view.can = built.can;
		view.comment_lines = built.comments;
		return;
	}
	view.comment_lines = commentLines(data, where);
	view.fields = collectFields(data, info.enumFieldMap, where, true).fields;
}

// Fills the expect_send payload of a step view.
// A CAN topic builds the pgn key. Any other topic walks fields and lists.
function applyExpect(view: StepView, topic: string, data: any, counters: StepCounters, catalog: TypeCatalog, where: string): void {
	const info = typeForTopic(catalog, topic, where);
	view.type_name = info.typeName;
	view.var_name = `data_out_${++counters.dataOut}`;
	if (info.isCan) {
		const built = canExpect(topic, data, view.var_name, where);
		view.is_can = true;
		view.can = built.can;
		view.comment_lines = built.comments;
		view.fields = built.fields;
		return;
	}
	view.topic_key = topic;
	view.comment_lines = commentLines(data, where);
	const collected = collectFields(data, info.enumFieldMap, where, false);
	view.fields = collected.fields;
	view.vectors = collected.vectors;
}

// Fills the expect_not_send payload of a step view.
// A CAN topic requires the pgn object. Any other topic rejects that object.
function applyAbsent(
	view: StepView,
	topic: string,
	payload: any,
	hasPayload: boolean,
	counters: StepCounters,
	catalog: TypeCatalog,
	where: string,
	keyword: string,
): void {
	const info = typeForTopic(catalog, topic, where);
	view.type_name = info.typeName;
	view.var_name = `data_out_${++counters.dataOut}`;
	if (info.isCan) {
		if (!hasPayload) fail(`${where}: ${keyword} attend un topic et un pgn`);
		const built = canAbsent(topic, payload, where);
		view.is_can = true;
		view.can = built.can;
		view.comment_lines = built.comments;
		return;
	}
	if (hasPayload) fail(`${where}: ${keyword} attend un topic`);
	view.topic_key = topic;
}

// Checks the payload of a periodic stop.
// A CAN topic requires the pgn object. Any other topic rejects that object.
// The generated step only resets the handle, so this does not fill the view.
function checkPeriodicStop(topic: string, payload: any, hasPayload: boolean, catalog: TypeCatalog, where: string, keyword: string): void {
	const info = typeForTopic(catalog, topic, where);
	if (info.isCan) {
		if (!hasPayload) fail(`${where}: ${keyword} attend un topic et un pgn`);
		absentPayload(payload, where);
		return;
	}
	if (hasPayload) fail(`${where}: ${keyword} attend un topic`);
}

const PERIODIC_KEYWORD: Record<PeriodicKind, string> = {
	receive: "periodic_receive",
	expect: "periodic_expect_send",
	absent: "periodic_expect_not_send",
};

// Arms or stops the periodic handle of one keyword and topic.
// A new arming replaces the previous handle. Stop without an active arming fails.
function armPeriodic(
	view: StepView,
	kind: PeriodicKind,
	period: number | "stop",
	topic: string,
	counters: StepCounters,
	arms: PeriodicArms,
	where: string,
): void {
	const map = arms[kind];
	const keyword = PERIODIC_KEYWORD[kind];
	if (period === "stop") {
		const handle = map.get(topic);
		if (handle === undefined) fail(`${where}: aucune répétition ${keyword} active pour "${topic}"`);
		view.is_stop = true;
		view.handle_name = handle;
		map.delete(topic);
		return;
	}
	const previous = map.get(topic);
	if (previous !== undefined) view.replaced_handle = previous;
	const next =
		kind === "receive" ? ++counters.periodicReceive : kind === "expect" ? ++counters.periodicExpect : ++counters.periodicAbsent;
	const handle = `${keyword}_${next}`;
	map.set(topic, handle);
	view.handle_name = handle;
	view.ms = String(period);
}

// Turns a step into its Mustache view.
// Numbers data_in_N and data_out_N. A CAN topic may call from_can; any other topic walks fields.
function toStepView(
	step: Step,
	index: number,
	steps: Step[],
	counters: StepCounters,
	arms: PeriodicArms,
	catalog: TypeCatalog,
	testName: string,
): StepView {
	const where = `test "${testName}", étape ${index + 1}`;
	const view = emptyStep(blankBefore(steps, index));
	switch (step[0]) {
		case "reset_expect":
			view.is_reset = true;
			return view;
		case "sleep_ms":
			view.is_sleep = true;
			view.ms = String(step[1]);
			return view;
		case "receive":
			view.is_receive = true;
			applyReceive(view, step[1], step[2], counters, catalog, where);
			return view;
		case "periodic_receive":
			view.is_periodic_receive = true;
			armPeriodic(view, "receive", step[1], step[2], counters, arms, where);
			if (step[1] === "stop") {
				checkPeriodicStop(step[2], step[3], step.length === 4, catalog, where, "periodic_receive");
				return view;
			}
			applyReceive(view, step[2], step[3], counters, catalog, where);
			return view;
		case "expect_send":
			view.is_expect_send = true;
			applyExpect(view, step[1], step[2], counters, catalog, where);
			return view;
		case "periodic_expect_send":
			view.is_periodic_expect_send = true;
			armPeriodic(view, "expect", step[1], step[2], counters, arms, where);
			if (step[1] === "stop") {
				checkPeriodicStop(step[2], step[3], step.length === 4, catalog, where, "periodic_expect_send");
				return view;
			}
			applyExpect(view, step[2], step[3], counters, catalog, where);
			return view;
		case "expect_not_send":
			view.is_expect_not_send = true;
			applyAbsent(view, step[1], step[2], step.length === 3, counters, catalog, where, "expect_not_send");
			return view;
		case "periodic_expect_not_send":
			view.is_periodic_expect_not_send = true;
			armPeriodic(view, "absent", step[1], step[2], counters, arms, where);
			applyAbsent(view, step[2], step[3], step.length === 4, counters, catalog, where, "periodic_expect_not_send");
			return view;
	}
}

// Turns each reference into the context printed by {{.}}.
// isLast is true only on the last item, so the template omits the comma there.
function referenceViews(references: string[]): ReferenceView[] {
	return references.map((text, index) => {
		const item = new String(text) as ReferenceView;
		item.isLast = index === references.length - 1;
		return item;
	});
}

// Assembles the view for the C++ file.
// Resets the variable counters and the periodic handles at the start of each test.
export function toView(suite: JsonTestSuite, catalog: TypeCatalog): View {
	const tests = suite.tests.map((test) => {
		const counters: StepCounters = { dataIn: 0, dataOut: 0, periodicReceive: 0, periodicExpect: 0, periodicAbsent: 0 };
		const arms: PeriodicArms = { receive: new Map(), expect: new Map(), absent: new Map() };
		return {
			method: toCppName(test.name, `test "${test.name}"`),
			references: referenceViews(test.references),
			steps: test.steps.map((step, index) => toStepView(step, index, test.steps, counters, arms, catalog, test.name)),
		};
	});
	return {
		suite_class: toCppName(suite.name, "nom de suite"),
		module_prefix: MODULE_PREFIX,
		use_virtual_time: suite.use_virtual_time,
		has_config_override: suite.config_override !== undefined,
		has_can: tests.some((test) => test.steps.some((step) => step.is_can)),
		config_override_json: suite.config_override !== undefined ? JSON.stringify(suite.config_override) : "",
		tests,
	};
}

// Loads a JSON file.
// Strips a leading BOM, then calls JSON.parse, which does not keep number spelling.
function readJson(filePath: string): any {
	let text = fs.readFileSync(filePath, "utf-8");
	if (text.charCodeAt(0) === 0xfeff) text = text.slice(1);
	return JSON.parse(text);
}

const DEFAULT_DEBUG_TEST = `TEST(DeviceModuleCore, SendsDefaultDebugMessage) {
  const core::Config config = core::loadConfig();
  DeviceModuleCore core{config};
  TestModuleWrapper wrapper{core, true};

  const core::DebugMessageStatus* sent = wrapper.expect.find_as<core::DebugMessageStatus>("/device/debug_message/status");
  ASSERT_NE(sent, nullptr) << "aucun message \\"/device/debug_message/status\\" envoyé";
  EXPECT_EQ(sent->value, config.debugMessage);
  EXPECT_EQ(sent->value, core::Config{}.debugMessage);
}

`;

// Renders one suite to src/test/gen.
// The default debug test stays on example1: it loads the file and is not a suite step.
function writeSuite(root: string, jsonName: string, cppName: string, keepDebugTest: boolean): void {
	const suite = asSuite(readJson(path.join(root, jsonName)));
	const catalog = asTypeCatalog(readJson(path.join(root, "types.json")));
	const view: View = toView(suite, catalog);
	let content = mustache.render(tpl, view, undefined, { escape: (v) => v }).replace(/\\\r?\n/g, "");
	if (keepDebugTest) {
		const closer = "}  // namespace";
		const at = content.lastIndexOf(closer);
		if (at < 0) fail("fin de namespace introuvable");
		content = content.slice(0, at) + DEFAULT_DEBUG_TEST + content.slice(at);
	}
	content = content.replace(/\r?\n/g, "\r\n");
	fs.writeFileSync(path.join(root, "src", "test", "gen", cppName), content);
}

if (import.meta.main) {
	const root = path.join(import.meta.dir, "..");
	writeSuite(root, "example1.json", "example1_test.cpp", true);
	writeSuite(root, "example2.json", "example2_test.cpp", false);
}
