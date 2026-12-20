import { describe, expect, test } from "bun:test";
import mustache from "mustache";
// @ts-expect-error cannot handle raw
import tpl from "./google_tests.cpp.mustache?raw";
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
	);
	return view.tests[0]!.steps;
}

function receiveLines(fields: FieldView[]): string[] {
	return fields.map((field) => (field.is_resize ? `data_in_1.${field.path}.resize(${field.value});` : `data_in_1.${field.path} = ${field.value};`));
}

function expectLines(fields: FieldView[]): string[] {
	return fields.map((field) => {
		const actual = field.lhs !== "" ? field.lhs : `data_out_1->${field.path}`;
		if (field.epsilon !== "") {
			if (field.integer_near) return `EXPECT_LE(ABS_DIFF(${actual}, ${field.value}), ${field.epsilon});`;
			return `EXPECT_NEAR(${actual}, ${field.value}, ${field.epsilon});`;
		}
		if (field.is_size) return `ASSERT_EQ(${actual}, ${field.value});`;
		return `EXPECT_${field.operator}(${actual}, ${field.value});`;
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
			"ASSERT_EQ(data_out_1->groups.size(), 1);",
			"ASSERT_EQ(data_out_1->groups[0].limits.size(), 1);",
			"EXPECT_EQ(data_out_1->groups[0].limits[0].level, core::EAlarmLevel::WARN);",
			"EXPECT_GE(data_out_1->groups[0].limits[0].value, 30);",
		]);
	});

	test("un nombre qui contient '.' est une égalité de float", () => {
		const step = steps([
			["expect_send", "/device/measure/status", { temperature: 30.5, humidity: 40, ratio: ["=", 1.25], other: ["!=", 1.5] }],
		])[0]!;
		expect(expectLines(step.fields)).toEqual([
			"EXPECT_FLOAT_EQ(data_out_1->temperature, 30.5);",
			"EXPECT_EQ(data_out_1->humidity, 40);",
			"EXPECT_FLOAT_EQ(data_out_1->ratio, 1.25);",
			"EXPECT_NE(data_out_1->other, 1.5);",
		]);
	});

	test("le tableau nu est la même égalité ordonnée", () => {
		const step = steps([["expect_send", "/device/measure/status", { matrix: [[1, 2], [3]] }]])[0]!;
		expect(expectLines(step.fields)).toEqual([
			"ASSERT_EQ(data_out_1->matrix.size(), 2);",
			"ASSERT_EQ(data_out_1->matrix[0].size(), 2);",
			"EXPECT_EQ(data_out_1->matrix[0][0], 1);",
			"EXPECT_EQ(data_out_1->matrix[0][1], 2);",
			"ASSERT_EQ(data_out_1->matrix[1].size(), 1);",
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
			"item.limits.size() == 1 && item.limits[0].level == core::EAlarmLevel::WARN && ABS_DIFF(item.limits[0].value, 40) <= 0.1",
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

function render(body: any[]): string {
	const view = toView(
		asSuite({
			name: "Suite",
			use_virtual_time: true,
			tests: [{ name: "Cas", steps: body }],
		}),
		catalog,
	);
	return mustache.render(tpl, view, undefined, { escape: (value) => value });
}

describe("répétitions", () => {
	test("periodic_receive arme une réception et periodic_expect_send efface le topic", () => {
		const armed = steps([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_expect_send", 100, "/device/measure/status", { temperature: [">=", 20] }],
		]);
		expect(armed[0]!.is_periodic_receive).toBe(true);
		expect(armed[0]!.is_receive).toBe(false);
		expect(armed[0]!.is_stop).toBe(false);
		expect(armed[0]!.handle_name).toBe("periodic_receive_1");
		expect(armed[0]!.replaced_handle).toBe("");
		expect(armed[0]!.ms).toBe("100");
		expect(receiveLines(armed[0]!.fields)).toEqual(["data_in_1.interval_ms = 100;"]);
		expect(armed[1]!.is_periodic_expect_send).toBe(true);
		expect(armed[1]!.handle_name).toBe("periodic_expect_send_1");
		expect(armed[1]!.topic_key).toBe("/device/measure/status");
		expect(expectLines(armed[1]!.fields)).toEqual(["EXPECT_GE(data_out_1->temperature, 20);"]);

		const source = render([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_expect_send", 100, "/device/measure/status", { temperature: [">=", 20] }],
		]);
		expect(source).toContain(
			"auto periodic_receive_1 = wrapper.GetTimer().executeAtEx(std::chrono::milliseconds(100), [&] {\n    core::ConfigStatus data_in_1{};\n    data_in_1.interval_ms = 100;\n    wrapper.GetCore().OnReceiveDeviceConfigStatus(data_in_1);\n  });",
		);
		expect(source).toContain('wrapper.expect.erase("/device/measure/status");');
		expect(source).toContain("EXPECT_NE(data_out_1, nullptr)");
		expect(source).not.toContain("ASSERT_NE(data_out_1, nullptr)");
	});

	test("un nouvel armement du même topic remplace le précédent", () => {
		const armed = steps([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_receive", 50, "/device/config/status", { interval_ms: 50 }],
			["periodic_expect_send", 100, "/device/measure/status", { temperature: 20 }],
			["periodic_expect_send", 200, "/device/measure/status", { temperature: 21 }],
		]);
		expect(armed[1]!.handle_name).toBe("periodic_receive_2");
		expect(armed[1]!.replaced_handle).toBe("periodic_receive_1");
		expect(armed[1]!.ms).toBe("50");
		expect(armed[3]!.handle_name).toBe("periodic_expect_send_2");
		expect(armed[3]!.replaced_handle).toBe("periodic_expect_send_1");

		const source = render([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_receive", 50, "/device/config/status", { interval_ms: 50 }],
		]);
		expect(source).toContain("periodic_receive_1.reset();\n  auto periodic_receive_2 = wrapper.GetTimer().executeAtEx(std::chrono::milliseconds(50)");
	});

	test("stop libère le handle et un armement suivant n'est pas un remplacement", () => {
		const armed = steps([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_expect_send", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_receive", "stop", "/device/config/status"],
			["periodic_expect_send", "stop", "/device/config/status"],
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
		]);
		expect(armed[2]!.is_stop).toBe(true);
		expect(armed[2]!.is_periodic_receive).toBe(true);
		expect(armed[2]!.handle_name).toBe("periodic_receive_1");
		expect(armed[3]!.is_stop).toBe(true);
		expect(armed[3]!.handle_name).toBe("periodic_expect_send_1");
		expect(armed[4]!.replaced_handle).toBe("");
		expect(armed[4]!.handle_name).toBe("periodic_receive_2");

		const source = render([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_receive", "stop", "/device/config/status"],
		]);
		expect(source).toContain("periodic_receive_1.reset();");
		expect(source).not.toContain("periodic_receive_1.reset();\n  auto");
	});

	test("deux topics restent deux répétitions", () => {
		const armed = steps([
			["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
			["periodic_receive", 100, "/device/measure/status", { temperature: 20 }],
		]);
		expect(armed[0]!.replaced_handle).toBe("");
		expect(armed[1]!.handle_name).toBe("periodic_receive_2");
		expect(armed[1]!.replaced_handle).toBe("");
	});

	test("une période invalide ou un stop sans armement est refusé", () => {
		expect(() => steps([["periodic_receive", 0, "/device/config/status", {}]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_receive", -5, "/device/config/status", {}]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_expect_send", 1.5, "/device/measure/status", {}]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_receive", "pause", "/device/config/status", {}]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_receive", 100, "/device/config/status"]])).toThrow("période, un topic et des données");
		expect(() => steps([["periodic_receive", "stop", "/device/config/status"]])).toThrow(
			'aucune répétition periodic_receive active pour "/device/config/status"',
		);
		expect(() => steps([["periodic_expect_send", "stop", "/device/measure/status"]])).toThrow(
			'aucune répétition periodic_expect_send active pour "/device/measure/status"',
		);
		expect(() =>
			steps([
				["periodic_receive", 100, "/device/config/status", { interval_ms: 100 }],
				["periodic_receive", "stop", "/device/config/status", { interval_ms: 100 }],
			]),
		).toThrow("periodic_receive attend un topic");
		expect(() =>
			steps([
				["periodic_expect_send", 100, "/device/measure/status", { temperature: 20 }],
				["periodic_expect_send", "stop", "/device/measure/status", { temperature: 20 }],
			]),
		).toThrow("periodic_expect_send attend un topic");
	});
});

const canCatalog = asTypeCatalog({
	CanMessageCommand: {
		topicList: ["/device/can_message/command"],
		enumFieldMap: {},
		isCan: true,
	},
	CanMessageStatus: {
		topicList: ["/device/can_message/status"],
		enumFieldMap: {},
		isCan: true,
	},
});

function canRender(body: any[]): string {
	const view = toView(
		asSuite({
			name: "Suite",
			use_virtual_time: true,
			tests: [{ name: "Cas", steps: body }],
		}),
		canCatalog,
	);
	return mustache.render(tpl, view, undefined, { escape: (value) => value });
}

describe("absence répétée", () => {
	test("periodic_expect_not_send arme une absence sans effacer le topic", () => {
		const armed = steps([
			["periodic_expect_send", 100, "/device/measure/status", { temperature: 20 }],
			["periodic_expect_not_send", 100, "/device/measure/status"],
		]);
		expect(armed[1]!.is_periodic_expect_not_send).toBe(true);
		expect(armed[1]!.is_expect_not_send).toBe(false);
		expect(armed[1]!.is_stop).toBe(false);
		expect(armed[1]!.handle_name).toBe("periodic_expect_not_send_1");
		expect(armed[1]!.replaced_handle).toBe("");
		expect(armed[1]!.ms).toBe("100");
		expect(armed[1]!.topic_key).toBe("/device/measure/status");

		const source = render([
			["periodic_expect_not_send", 100, "/device/measure/status"],
		]);
		expect(source).toContain(
			'auto periodic_expect_not_send_1 = wrapper.GetTimer().executeAtEx(std::chrono::milliseconds(100), [&] {\n    const core::MeasureStatus* data_out_1 = wrapper.expect.find_as<core::MeasureStatus>("/device/measure/status");\n    EXPECT_EQ(data_out_1, nullptr) << "un message \\"/device/measure/status\\" inattendu";\n  });',
		);
		expect(source).not.toContain("erase");
	});

	test("un nouvel armement du même topic remplace le précédent", () => {
		const armed = steps([
			["periodic_expect_not_send", 100, "/device/measure/status"],
			["periodic_expect_not_send", 50, "/device/measure/status"],
		]);
		expect(armed[1]!.handle_name).toBe("periodic_expect_not_send_2");
		expect(armed[1]!.replaced_handle).toBe("periodic_expect_not_send_1");
		expect(armed[1]!.ms).toBe("50");

		const source = render([
			["periodic_expect_not_send", 100, "/device/measure/status"],
			["periodic_expect_not_send", 50, "/device/measure/status"],
		]);
		expect(source).toContain(
			"periodic_expect_not_send_1.reset();\n  auto periodic_expect_not_send_2 = wrapper.GetTimer().executeAtEx(std::chrono::milliseconds(50)",
		);
	});

	test("stop libère le handle et laisse les autres répétitions en place", () => {
		const armed = steps([
			["periodic_receive", 100, "/device/measure/status", { temperature: 20 }],
			["periodic_expect_not_send", 100, "/device/measure/status"],
			["periodic_expect_not_send", "stop", "/device/measure/status"],
			["periodic_expect_not_send", 100, "/device/measure/status"],
			["periodic_receive", 50, "/device/measure/status", { temperature: 21 }],
		]);
		expect(armed[2]!.is_stop).toBe(true);
		expect(armed[2]!.handle_name).toBe("periodic_expect_not_send_1");
		expect(armed[3]!.replaced_handle).toBe("");
		expect(armed[3]!.handle_name).toBe("periodic_expect_not_send_2");
		expect(armed[4]!.replaced_handle).toBe("periodic_receive_1");

		const source = render([
			["periodic_expect_not_send", 100, "/device/measure/status"],
			["periodic_expect_not_send", "stop", "/device/measure/status"],
		]);
		expect(source).toContain("periodic_expect_not_send_1.reset();");
		expect(source).not.toContain("erase");
	});

	test("une période invalide, un stop sans armement ou un objet hors CAN est refusé", () => {
		expect(() => steps([["periodic_expect_not_send", 0, "/device/measure/status"]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_expect_not_send", "pause", "/device/measure/status"]])).toThrow("période entière strictement positive");
		expect(() => steps([["periodic_expect_not_send", "stop", "/device/measure/status"]])).toThrow(
			'aucune répétition periodic_expect_not_send active pour "/device/measure/status"',
		);
		expect(() => steps([["periodic_expect_not_send", 100, "/device/measure/status", { temperature: 1 }]])).toThrow("attend un topic");
	});

	test("config_override est un objet optionnel recopié tel quel", () => {
		const absent = toView(
			asSuite({
				name: "Suite",
				use_virtual_time: true,
				tests: [{ name: "Cas", steps: [["reset_expect"]] }],
			}),
			catalog,
		);
		expect(absent.has_config_override).toBe(false);
		expect(absent.config_override_json).toBe("");

		const present = toView(
			asSuite({
				name: "Suite",
				use_virtual_time: true,
				config_override: { probe: { kind: "TEMP" } },
				tests: [{ name: "Cas", steps: [["reset_expect"]] }],
			}),
			catalog,
		);
		expect(present.has_config_override).toBe(true);
		expect(present.config_override_json).toBe('{"probe":{"kind":"TEMP"}}');

		expect(() =>
			asSuite({
				name: "Suite",
				use_virtual_time: true,
				config_override: "override",
				tests: [],
			}),
		).toThrow('champ "config_override" : objet attendu');
	});

	test("un topic CAN exige un pgn et n'efface pas la trame", () => {
		const source = canRender([["periodic_expect_not_send", 100, "/device/can_message/status", { pgn: "P_48545" }]]);
		expect(source).toContain('std::string can_key(const std::string& topic, core::T_PgnType pgn)');
		expect(source).toContain('can_key("/device/can_message/status/", core::T_PgnType::P_48545)');
		expect(source).toContain('EXPECT_EQ(data_out_1, nullptr) << "un message \\"P_48545\\" inattendu"');
		expect(source).not.toContain("erase");
		expect(() => canRender([["periodic_expect_not_send", 100, "/device/can_message/status"]])).toThrow("attend un topic et un pgn");
		expect(() => canRender([["periodic_expect_not_send", 100, "/device/can_message/status", {}]])).toThrow('"pgn" est requis');
	});

	test("stop d'une répétition CAN ne retient que le pgn", () => {
		const source = canRender([
			["periodic_receive", 100, "/device/can_message/status", { pgn: "P_578" }],
			["periodic_expect_send", 100, "/device/can_message/status", { pgn: "P_578" }],
			["periodic_receive", "stop", "/device/can_message/status", { pgn: "P_578" }],
			["periodic_expect_send", "stop", "/device/can_message/status", { pgn: "P_48545" }],
		]);
		expect(source).toContain("periodic_receive_1.reset();");
		expect(source).toContain("periodic_expect_send_1.reset();");
		expect(source).not.toContain("periodic_receive_1.reset();\n  auto");
		expect(() =>
			canRender([
				["periodic_receive", 100, "/device/can_message/status", { pgn: "P_578" }],
				["periodic_receive", "stop", "/device/can_message/status"],
			]),
		).toThrow("periodic_receive attend un topic et un pgn");
		expect(() =>
			canRender([
				["periodic_expect_send", 100, "/device/can_message/status", { pgn: "P_578" }],
				["periodic_expect_send", "stop", "/device/can_message/status", { pgn: "P_578", start_bit: 4 }],
			]),
		).toThrow('champ "start_bit" inattendu');
	});

	test("les références précèdent TEST_F", () => {
		const listed = mustache.render(
			tpl,
			toView(
				asSuite({
					name: "Suite",
					use_virtual_time: true,
					tests: [{ name: "Cas", references: ["Ref_1", "Ref_2"], steps: [["reset_expect"]] }],
				}),
				catalog,
			),
			undefined,
			{ escape: (value) => value },
		);
		expect(listed).toContain('// References: ["Ref_1", "Ref_2"]\nTEST_F(Suite, Cas)');
		expect(listed).toContain("// clang-format off\n// References:");
		expect(listed).toContain("// clang-format on");
		expect(listed).not.toContain("can_key");

		const empty = render([["reset_expect"]]);
		expect(empty).toContain("// References: []\nTEST_F(Suite, Cas)");
		expect(() =>
			asSuite({
				name: "Suite",
				use_virtual_time: true,
				tests: [{ name: "Cas", references: ["Ref_1", 2], steps: [] }],
			}),
		).toThrow('"references" doit être une liste de chaînes');
	});

	test("une chaîne de bits accepte les espaces", () => {
		const renderBits = (data: string) =>
			mustache.render(
				tpl,
				toView(
					asSuite({
						name: "Suite",
						use_virtual_time: true,
						tests: [{ name: "Cas", steps: [["receive", "/device/can_message/command", { pgn: "P_578", start_bit: 4, data }]] }],
					}),
					asTypeCatalog({
						CanMessageCommand: { topicList: ["/device/can_message/command"], enumFieldMap: {}, isCan: true },
					}),
				),
				undefined,
				{ escape: (value) => value },
			);
		const source = renderBits("10 11");
		expect(source).toContain('utils::test::from_can("1011", 4)');
		expect(source).toContain("data_in_1.pgn = core::T_PgnType::P_578");
		expect(source).toContain("core::CanMessageCommand data_in_1{}");
		expect(source).toContain("wrapper.GetCore().OnReceiveDeviceCanMessageCommand(data_in_1)");
		expect(() => renderBits("   ")).toThrow("chaîne de 0, de 1 et d'espaces");
		expect(() => renderBits("102")).toThrow("chaîne de 0, de 1 et d'espaces");
	});
});

describe("fenêtre CAN", () => {
	test("une chaîne sans bit_count prend sa longueur, espaces ignorés", () => {
		const source = canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, data: "0111 010" }]]);
		expect(source).toContain('EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 3, 7), utils::test::from_can("0111010", 3))');
		expect(source).toContain("EXPECT_EQ(data_out_1->pgn, core::T_PgnType::P_578)");
		expect(source).toContain('can_key("/device/can_message/status/", core::T_PgnType::P_578)');
	});

	test("bit_count, resolution et offset sont ajoutés aux deux appels", () => {
		const scaled = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, offset: 5, data: "0111010" }],
		]);
		expect(scaled).toContain('EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 3, 8, 0.1, 5), utils::test::from_can("0111010", 3, 0.1, 5))');

		const resolution = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, data: "0111010", resolution: 0.5 }],
		]);
		expect(resolution).toContain('EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 3, 7, 0.5), utils::test::from_can("0111010", 3, 0.5))');

		const offset = canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, data: "0111010", offset: 5 }]]);
		expect(offset).toContain('EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 3, 7, 1, 5), utils::test::from_can("0111010", 3, 1, 5))');
	});

	test("une comparaison numérique utilise la fenêtre", () => {
		const source = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 4, bit_count: 4, data: [">=", 11] }],
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 4, data: ["~=", "1011", 0] }],
		]);
		expect(source).toContain("EXPECT_GE(utils::test::masked_from_can(data_out_1->data, 4, 4), utils::test::from_can(11, 4))");
		expect(source).toContain('EXPECT_LE(ABS_DIFF(utils::test::masked_from_can(data_out_2->data, 4, 4), utils::test::from_can("1011", 4)), 0ULL)');
	});

	test("un nombre avec resolution et offset reste flottant", () => {
		const received = canRender([
			["receive", "/device/can_message/command", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, offset: 5, data: 58 }],
		]);
		expect(received).toContain("data_in_1.data = static_cast<uint64_t>(std::llround(utils::test::from_can(58, 0.1, 5))) << 3");

		const compared = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, offset: 5, data: 58 }],
		]);
		expect(compared).toContain(
			"EXPECT_FLOAT_EQ(utils::test::masked_from_can<double>(data_out_1->data, 3, 8, 0.1, 5), utils::test::from_can(58, 0.1, 5))",
		);

		const lower = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, data: [">=", 58] }],
		]);
		expect(lower).toContain("EXPECT_GE(utils::test::masked_from_can<double>(data_out_1->data, 3, 8, 0.1), utils::test::from_can(58, 0.1))");

		const near = canRender([
			["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, offset: 5, data: ["~=", 58, 1] }],
		]);
		expect(near).toContain("EXPECT_NEAR(utils::test::masked_from_can<double>(data_out_1->data, 3, 8, 0.1, 5), utils::test::from_can(58, 0.1, 5), 1)");

		const fraction = canRender([["receive", "/device/can_message/command", { pgn: "P_578", start_bit: 4, bit_count: 2, data: 1.5 }]]);
		expect(fraction).toContain("data_in_1.data = static_cast<uint64_t>(std::llround(utils::test::from_can(1.5, 1))) << 4");

		expect(() =>
			canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0, data: 58 }]]),
		).toThrow("différent de 0");
	});

	test("un nombre sans bit_count, ou une valeur trop large, est refusé", () => {
		expect(() => canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 4, data: 11 }]])).toThrow(
			'"bit_count" est requis quand "data" est un nombre',
		);
		expect(() => canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 4, bit_count: 3, data: "1011" }]])).toThrow(
			'"data" dépasse "bit_count"',
		);
		expect(() => canRender([["expect_send", "/device/can_message/status", { pgn: "P_578", start_bit: 4, bit_count: 2, data: 4 }]])).toThrow(
			'"data" ne tient pas dans "bit_count"',
		);
		expect(() => canRender([["receive", "/device/can_message/status", { pgn: "P_578", bit_count: 4 }]])).toThrow('"bit_count" exige "data"');
		expect(() => canRender([["expect_not_send", "/device/can_message/status", { pgn: "578" }]])).toThrow("nom d'énumérateur");
	});
});

describe("liste CAN", () => {
	test("receive assemble les fenêtres avec |", () => {
		const source = canRender([
			[
				"receive",
				"/device/can_message/command",
				[
					{ pgn: "P_578", start_bit: 0, bit_count: 4, data: 5 },
					{ pgn: "P_578", start_bit: 4, data: "1011" },
				],
			],
		]);
		expect(source).toContain("data_in_1.pgn = core::T_PgnType::P_578");
		expect(source).toContain('data_in_1.data = utils::test::from_can(5, 0) | utils::test::from_can("1011", 4)');
		expect(source).toContain('// { "pgn": "P_578", "start_bit": 0, "bit_count": 4, "data": 5 }');
		expect(source).toContain('// { "pgn": "P_578", "start_bit": 4, "data": "1011" }');
	});

	test("un stockage flottant est parenthésé dans l'OU", () => {
		const source = canRender([
			[
				"receive",
				"/device/can_message/command",
				[
					{ pgn: "P_578", start_bit: 3, bit_count: 8, resolution: 0.1, offset: 5, data: 58 },
					{ pgn: "P_578", start_bit: 16, bit_count: 4, data: 5 },
				],
			],
		]);
		expect(source).toContain(
			"data_in_1.data = (static_cast<uint64_t>(std::llround(utils::test::from_can(58, 0.1, 5))) << 3) | utils::test::from_can(5, 16)",
		);
	});

	test("expect_send compare chaque fenêtre", () => {
		const source = canRender([
			[
				"expect_send",
				"/device/can_message/status",
				[
					{ pgn: "P_578", start_bit: 0, bit_count: 4, data: [">=", 5] },
					{ pgn: "P_578", start_bit: 4, data: ["~=", "1011", 0] },
				],
			],
		]);
		expect(source).toContain("EXPECT_EQ(data_out_1->pgn, core::T_PgnType::P_578)");
		expect(source).toContain("EXPECT_GE(utils::test::masked_from_can(data_out_1->data, 0, 4), utils::test::from_can(5, 0))");
		expect(source).toContain('EXPECT_LE(ABS_DIFF(utils::test::masked_from_can(data_out_1->data, 4, 4), utils::test::from_can("1011", 4)), 0ULL)');
		expect(source.match(/EXPECT_EQ\(data_out_1->pgn/g)?.length).toBe(1);
	});

	test("periodic_receive et periodic_expect_send acceptent la liste", () => {
		const source = canRender([
			[
				"periodic_receive",
				100,
				"/device/can_message/command",
				[
					{ pgn: "P_578", start_bit: 0, bit_count: 4, data: 5 },
					{ pgn: "P_578", start_bit: 4, data: "1011" },
				],
			],
			[
				"periodic_expect_send",
				100,
				"/device/can_message/status",
				[
					{ pgn: "P_578", start_bit: 0, bit_count: 4, data: 5 },
					{ pgn: "P_578", start_bit: 4, bit_count: 4, data: 11 },
				],
			],
		]);
		expect(source).toContain('data_in_1.data = utils::test::from_can(5, 0) | utils::test::from_can("1011", 4)');
		expect(source).toContain("EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 0, 4), utils::test::from_can(5, 0))");
		expect(source).toContain("EXPECT_EQ(utils::test::masked_from_can(data_out_1->data, 4, 4), utils::test::from_can(11, 4))");
	});

	test("une liste vide, un pgn différent ou un chevauchement est refusé", () => {
		expect(() => canRender([["receive", "/device/can_message/command", []]])).toThrow("liste CAN vide");
		expect(() =>
			canRender([
				[
					"receive",
					"/device/can_message/command",
					[
						{ pgn: "P_578", start_bit: 0, bit_count: 4, data: 5 },
						{ pgn: "P_48545", start_bit: 4, data: "1011" },
					],
				],
			]),
		).toThrow('"pgn" doit être le même pour tous les éléments');
		expect(() =>
			canRender([
				[
					"receive",
					"/device/can_message/command",
					[
						{ pgn: "P_578", start_bit: 0, bit_count: 8, data: 5 },
						{ pgn: "P_578", start_bit: 4, data: "1011" },
					],
				],
			]),
		).toThrow("fenêtres CAN qui se chevauchent");
		expect(() => canRender([["receive", "/device/can_message/command", [{ pgn: "P_578" }, "P_578"]]])).toThrow("objet attendu");
		expect(() => canRender([["expect_not_send", "/device/can_message/status", [{ pgn: "P_578" }]]])).toThrow("objet attendu");
	});
});
