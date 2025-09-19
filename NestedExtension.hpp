#pragma once
#include <Godot/classes/node.hpp>
#include <Godot/classes/character_body2d.hpp>
#include <Godot/classes/tile_map_layer.hpp>
#include <Godot/variant/packed_vector2_array.hpp>
#include <Godot/classes/a_star2d.hpp>
using namespace godot;
using namespace jenova::sdk;

class NestedExtension : public Node {
	GDCLASS(NestedExtension, Node);

protected:
	static void _bind_methods();

public:
	void _ready() override;
	void _process(double delta) override;
	void IniciarMovimientoPorCamino(CharacterBody2D* playerVar, const PackedVector2Array& camino);
	void set_player_position(CharacterBody2D* self, const Vector2i& cell_pos);
		// Nuevo: construcción de grid A*
	AStar2D* BuildAStarGrid(TileMapLayer* tile_map);
};
