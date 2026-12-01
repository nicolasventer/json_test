import { describe, expect, test } from "bun:test";
import { asSuite, asTypeCatalog, toView, type FieldView } from "./index";

const catalog = asTypeCatalog({
	MeasureStatus: {
		topicList: ["/device/measure/status"],
		enumFieldMap: { "groups.*.limits.*.level": "EAlarmLevel" },
	},
	ConfigStatus: {
		topicList: ["/device/config/status"],
		enumFieldMap: {},
	},
});

function steps(body: any[]) {
	const view = toView(
		asSuite({
			name: "Suite",
			use_virtual_time: true,
			tests: [{ name: "Cas", steps: body }],
		}),
		catalog,
		{},
	);
	return view.tests[0]!.steps;
}

function receiveLines(fields: FieldView[]): string[] {
	return fields.map((field) => (field.is_resize ? `data_in_1.${field.path}.resize(${field.value});` : `data_in_1.${field.path} = ${field.value};`));
}

function expectLines(fields: FieldView[]): string[] {
	return fields.map((field) => {
		if (field.epsilon !== "") {
			if (field.integer_near) return `EXPECT_LE(ABS_DIFF(data_out_1->${field.path}, ${field.value}), ${field.epsilon});`;
			return `EXPECT_NEAR(data_out_1->${field.path}, ${field.value}, ${field.epsilon});`;
		}
		return `EXPECT_${field.operator}(data_out_1->${field.path}, ${field.value});`;
	});
}

describe("listes imbriquées", () => {
	test("receive écrit une liste de listes par resize", () => {
		const step = steps([["receive", "/device/config/status", { matrix: [[1, 2], [3]] }]])[0]!;
		expect(receiveLines(step.fields)).toEqual([
			"data_in_1.matrix.resize(2);",
			"data_in_1.matrix[0].resize(2);",
			"data_in_1.matrix[0][0] = 1;",
			"data_in_1.matrix[0][1] = 2;",
			"data_in_1.matrix[1].resize(1);",
			"data_in_1.matrix[1][0] = 3;",
		]);
	});

	test("receive écrit une liste dans un objet de liste", () => {
		const step = steps([["receive", "/device/config/status", { groups: [{ rows: [[1], [2, 3]] }] }]])[0]!;
		expect(receiveLines(step.fields)).toEqual([
			"data_in_1.groups.resize(1);",
			"data_in_1.groups[0].rows.resize(2);",
			"data_in_1.groups[0].rows[0].resize(1);",
			"data_in_1.groups[0].rows[0][0] = 1;",
			"data_in_1.groups[0].rows[1].resize(2);",
			"data_in_1.groups[0].rows[1][0] = 2;",
			"data_in_1.groups[0].rows[1][1] = 3;",
		]);
	});

	test("receive refuse un opérateur dans une liste", () => {
		expect(() => steps([["receive", "/device/config/status", { matrix: [["=", [1, 2]]] }]])).toThrow("valeur exacte attendue");
		expect(() => steps([["receive", "/device/config/status", { groups: [{ rows: ["contains", [1]] }] }]])).toThrow("n'est pas admis dans un receive");
	});

	test("= imbrique une liste dans un objet et garde les opérateurs scalaires", () => {
		const step = steps([
			[
				"expect_send",
				"/device/measure/status",
				{ groups: ["=", [{ limits: [{ level: "WARN", value: [">=", 30] }] }]] },
			],
		])[0]!;
		expect(expectLines(step.fields)).toEqual([
			"EXPECT_EQ(data_out_1->groups.size(), 1);",
			"EXPECT_EQ(data_out_1->groups[0].limits.size(), 1);",
			"EXPECT_EQ(data_out_1->groups[0].limits[0].level, EAlarmLevel::WARN);",
			"EXPECT_GE(data_out_1->groups[0].limits[0].value, 30);",
		]);
	});

	test("un nombre qui contient '.' est une égalité de double", () => {
		const step = steps([
			["expect_send", "/device/measure/status", { temperature: 30.5, humidity: 40, ratio: ["=", 1.25], other: ["!=", 1.5] }],
		])[0]!;
		expect(expectLines(step.fields)).toEqual([
			"EXPECT_DOUBLE_EQ(data_out_1->temperature, 30.5);",
			"EXPECT_EQ(data_out_1->humidity, 40);",
			"EXPECT_DOUBLE_EQ(data_out_1->ratio, 1.25);",
			"EXPECT_NE(data_out_1->other, 1.5);",
		]);
	});

	test("le tableau nu est la même égalité ordonnée", () => {
		const step = steps([["expect_send", "/device/measure/status", { matrix: [[1, 2], [3]] }]])[0]!;
		expect(expectLines(step.fields)).toEqual([
			"EXPECT_EQ(data_out_1->matrix.size(), 2);",
			"EXPECT_EQ(data_out_1->matrix[0].size(), 2);",
			"EXPECT_EQ(data_out_1->matrix[0][0], 1);",
			"EXPECT_EQ(data_out_1->matrix[0][1], 2);",
			"EXPECT_EQ(data_out_1->matrix[1].size(), 1);",
			"EXPECT_EQ(data_out_1->matrix[1][0], 3);",
		]);
	});

	test("contains, != et not_contains comparent une liste en : ou = dans le prédicat", () => {
		const contains = steps([["expect_send", "/device/measure/status", { rows: ["contains", [[1, 2], ["=", [3, 4]]]] }]])[0]!;
		expect(contains.vectors).toEqual([
			{
				path: "rows",
				check: "CONTAINS",
				elements: [
					{ expr: "item.size() == 2 && item[0] == 1 && item[1] == 2" },
					{ expr: "item.size() == 2 && item[0] == 3 && item[1] == 4" },
				],
			},
		]);

		const nestedObject = steps([
			["expect_send", "/device/measure/status", { groups: ["contains", [{ limits: ["=", [{ level: "WARN", value: ["~=", 40, 0.1] }]] }]] }],
		])[0]!;
		expect(nestedObject.vectors[0]!.elements[0]!.expr).toBe(
			"item.limits.size() == 1 && item.limits[0].level == EAlarmLevel::WARN && ABS_DIFF(item.limits[0].value, 40) <= 0.1",
		);

		const listOfLists = steps([["expect_send", "/device/measure/status", { groups: ["!=", [{ rows: [[1, 2], [3]] }]] }]])[0]!;
		expect(listOfLists.vectors[0]).toEqual({
			path: "groups",
			check: "LIST_NE",
			elements: [
				{
					expr: "item.rows.size() == 2 && item.rows[0].size() == 2 && item.rows[0][0] == 1 && item.rows[0][1] == 2 && item.rows[1].size() == 1 && item.rows[1][0] == 3",
				},
			],
		});

		const absent = steps([["expect_send", "/device/measure/status", { rows: ["not_contains", [[1]]] }]])[0]!;
		expect(absent.vectors[0]!.check).toBe("NOT_CONTAINS");
		expect(absent.vectors[0]!.elements[0]!.expr).toBe("item.size() == 1 && item[0] == 1");
	});

	test("!=, contains et not_contains restent refusés dans une liste", () => {
		expect(() => steps([["expect_send", "/device/measure/status", { groups: ["=", [{ limits: ["contains", [1]] }]] }]])).toThrow(
			"contains n'est pas admis dans une liste",
		);
		expect(() => steps([["expect_send", "/device/measure/status", { rows: ["contains", [["!=", [1]]]] }]])).toThrow(
			"!= n'est pas admis dans une liste",
		);
		expect(() => steps([["expect_send", "/device/measure/status", { rows: ["not_contains", [{ inner: ["not_contains", [1]] }]] }]])).toThrow(
			"not_contains n'est pas admis dans une liste",
		);
	});
});
