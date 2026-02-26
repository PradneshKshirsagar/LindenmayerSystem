#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#define _USE_MATH_DEFINES
#include <math.h>
#include <map>
#include <algorithm>
#include <stack>

struct Point
{
public:
	double x, y;
	Point() : x{ 0 }, y{ 0 } {}
	Point(double x_, double y_) : x{ x_ }, y{ y_ } {}
	Point operator+(Point other) { return Point(x + other.x, y + other.y); }
	Point operator-(Point other) { return Point(x - other.x, y - other.y); }
};

std::ostream& operator<<(std::ostream& os, Point p)
{
	os << "(" << p.x << ", " << p.y << ")";
	return os;
}

//clockwise
Point rotate(Point origin, Point p, double angle)
{
	double sintheta = sin(angle);
	double costheta = cos(angle);
	Point temp{ p - origin };
	double x = temp.x * costheta + temp.y * sintheta;
	double y = -temp.x * sintheta + temp.y * costheta;
	return origin + Point(x, y);
}

struct TurtleState
{
	Point pos;
	double dir;
	TurtleState() : pos{ 0, 0 }, dir{ 0 } {}
	TurtleState(Point p, double d) : pos{ p }, dir{ d } {}
};

class Turtle
{
private:
	TurtleState state{};
	std::vector<Point> vertices{ state.pos };
	std::vector<bool> edges{};

public:
	Turtle() = default;

	void forward(double dist, bool draw = true)
	{
		Point displacement_vector = rotate(Point(0, 0), Point(0, dist), state.dir);
		state.pos = state.pos + displacement_vector;
		vertices.push_back(state.pos);
		edges.push_back(draw);
	}

	void backward(double dist, bool draw = true) { forward(-dist, draw); }

	void left(double direction) { state.dir -= direction; }

	void right(double direction) { state.dir += direction; }

	void set_state(TurtleState new_state, bool draw = false)
	{
		state = new_state;
		vertices.push_back(state.pos);
		edges.push_back(draw);
	}

	TurtleState get_state() { return state; }

	void writefile(std::string filename)
	{
		std::ofstream file;
		file.open(filename, std::ios::out);

		for (Point& vert : vertices) { file << "v " << vert.x << " " << vert.y << " 0" << std::endl; }

		for (int i = 0; i < edges.size(); i++) { if (edges.at(i)) { file << "l " << i + 1 << " " << i + 2 << std::endl; } }

		file.close();
	}
};

enum class Command { ForwardDraw, ForwardEmpty, TurnLeft, TurnRight, ReverseDirection, PushState, PopState, MultiplyUnitLength, DivideUnitLength };

struct LSystem
{
	std::map<char, Command> definitions;
	std::vector<char> axiom;
	std::map<char, std::vector<char>> rules;
	double angle;
	double unit_length;
	double length_factor;

	std::stack<TurtleState> state_stack;

	std::vector<Command> instructions;

	Turtle turtle;

	LSystem(std::map<char, Command> definitions, std::vector<char> axiom, std::map<char, std::vector<char>> rules, double angle, double unit_length = 1, double length_factor = 1.5)
		: definitions{ definitions }, axiom{ axiom }, rules{ rules }, angle{ angle }, unit_length{ unit_length }, length_factor{ length_factor } {
		state_stack.push(TurtleState());
	}

	void write_instructions(int depth)
	{
		std::vector<char> char_instructions = axiom;

		for (int d = 0; d < depth; d++)
		{
			//make a temporary variable to assign to char_instructions
			std::vector<char> temp;

			//loop through each char in char_instructions
			//if char has a rules, replace it, else add as it is
			for (int i = 0; i < char_instructions.size(); i++)
			{
				if (rules.find(char_instructions.at(i)) != rules.end())
				{
					std::vector<char> replacement = rules.at(char_instructions.at(i));
					temp.insert(temp.end(), replacement.begin(), replacement.end());
				}
				else { temp.push_back(char_instructions.at(i)); }
			}

			//replace char_instructions with temp
			char_instructions = temp;
		}

		//now replace chars with their defintions, and ignore undefined/variable chars, appending to instructions
		instructions.clear();
		for (char c : char_instructions) { if (definitions.find(c) != definitions.end()) { instructions.push_back(definitions.at(c)); } }
	}

	void execute_command(Command command)
	{
		switch (command)
		{
		case Command::ForwardDraw:
		{
			turtle.forward(unit_length);
			state_stack.pop();
			state_stack.push(turtle.get_state());
			break;
		}
		case Command::ForwardEmpty:
		{
			turtle.forward(unit_length, false);
			state_stack.pop();
			state_stack.push(turtle.get_state());
			break;
		}
		case Command::TurnLeft:
		{
			turtle.left(angle);
			state_stack.pop();
			state_stack.push(turtle.get_state());
			break;
		}
		case Command::TurnRight:
		{
			turtle.right(angle);
			state_stack.pop();
			state_stack.push(turtle.get_state());
			break;
		}
		case Command::ReverseDirection:
		{
			turtle.left(M_PI);
			state_stack.pop();
			state_stack.push(turtle.get_state());
			break;
		}
		case Command::PushState:
		{
			state_stack.push(turtle.get_state());
			turtle.set_state(state_stack.top());
			break;
		}
		case Command::PopState:
		{
			state_stack.pop();
			turtle.set_state(state_stack.top());
			break;
		}
		case Command::MultiplyUnitLength:
		{
			unit_length *= length_factor;
			break;
		}
		case Command::DivideUnitLength:
		{
			unit_length /= length_factor;
			break;
		}
		}
	}

	void draw(std::string filename)
	{
		std::for_each(instructions.begin(), instructions.end(), [this](Command command) {execute_command(command);});
		turtle.writefile(filename);
		std::cout << "Done " << filename << std::endl;
	}
};

void one_way_grass(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'X' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F' });
	rules['X'] = std::vector<char>({ 'F', '-', '[', '[', 'X', ']', '+', 'X', ']', '+', 'F', '[', '+', 'F', 'X', ']', '-', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 8, unit_length };
	ls.write_instructions(depth);
	ls.draw("one_way_grass.obj");
}

void xmas_tree(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['>'] = Command::MultiplyUnitLength;
	definitions['<'] = Command::DivideUnitLength;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'a' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ '>', 'F', '<' });
	rules['a'] = std::vector<char>({ 'F', '[', '+', 'x', ']', 'F', 'b' });
	rules['b'] = std::vector<char>({ 'F', '[', '-', 'y', ']', 'F', 'a' });
	rules['x'] = std::vector<char>({ 'a' });
	rules['y'] = std::vector<char>({ 'b' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length, 1.36 };
	ls.write_instructions(depth);
	ls.draw("xmas_tree.obj");
}

void bush(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'Y' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', '[', '-', 'F', 'F', 'F', ']', '[', '+', 'F', 'F', 'F', ']', 'F', 'X' });
	rules['Y'] = std::vector<char>({ 'Y', 'F', 'X', '[', '+', 'Y', ']', '[', '-', 'Y', ']' });

	LSystem ls{ definitions, axiom, rules, 30 * M_PI / 180, unit_length, 1.36 };
	ls.write_instructions(depth);
	ls.draw("bush.obj");
}

void dense_grass(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '+', '[', '+', 'F', '-', 'F', '-', 'F', ']', '-', '[', '-', 'F', '+', 'F', '+', 'F', ']' });

	LSystem ls{ definitions, axiom, rules, M_PI / 8, unit_length };
	ls.write_instructions(depth);
	ls.draw("dense_grass.obj");
}

void dense_tree(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '[', '+', 'F', 'F', ']', '[', '-', 'F', 'F', ']', 'F', '[', '-', 'F', ']', '[', '+', 'F', ']', 'F' });

	LSystem ls{ definitions, axiom, rules, 35 * M_PI / 180, unit_length };
	ls.write_instructions(depth);
	ls.draw("dense_tree.obj");
}

void wheat(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'V', 'Z', 'F', 'F', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['V'] = std::vector<char>({ '[', '+', '+', '+', 'W', ']', '[', '-', '-', '-', 'W', ']', 'Y', 'V' });
	rules['W'] = std::vector<char>({ '+', 'X', '[', '-', 'W', ']', 'Z' });
	rules['X'] = std::vector<char>({ '-', 'W', '[', '+', 'X', ']', 'Z' });
	rules['Y'] = std::vector<char>({ 'Y', 'Z' });
	rules['Z'] = std::vector<char>({ '[', '-', 'F', 'F', 'F', ']', '[', '+', 'F', 'F', 'F', ']', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 9, unit_length };
	ls.write_instructions(depth);
	ls.draw("wheat.obj");
}

void acacia(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['>'] = Command::MultiplyUnitLength;
	definitions['<'] = Command::DivideUnitLength;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'F', 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ '<', '[', '-', 'F', 'X', ']' ,'+', 'F', 'X', '>' });

	LSystem ls{ definitions, axiom, rules, M_PI / 9, unit_length };
	ls.write_instructions(depth);
	ls.draw("acacia.obj");
}

void one_way_tree(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'X' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F' });
	rules['X'] = std::vector<char>({ 'F', '[', '+', 'X', ']', 'F', '[', '-', 'X', ']', '+', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 9, unit_length };
	ls.write_instructions(depth);
	ls.draw("one_way_tree.obj");
}

void algae(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['f'] = Command::ForwardEmpty;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'a', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['a'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '+', '+', '+', 'h', ']', '[', '-', '-', '-', 'q', ']', 'f', 'b' });
	rules['b'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '+', '+', '+', 'h', ']', '[', '-', '-', '-', 'q', ']', 'f', 'c' });
	rules['c'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '+', '+', '+', 'f', 'a', ']', 'f', 'd' });
	rules['d'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '+', '+', '+', 'h', ']', '[', '-', '-', '-', 'q', ']', 'f', 'e' });
	rules['e'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '+', '+', '+', 'h', ']', '[', '-', '-', '-', 'q', ']', 'f', 'g' });
	rules['g'] = std::vector<char>({ 'F', 'F', 'F', 'F', 'F', 'v', '[', '-', '-', '-', 'f', 'a', ']', 'f', 'a' });
	rules['h'] = std::vector<char>({ 'i', 'f', 'F', 'F' });
	rules['i'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '-', '-', 'm', ']', 'j' });
	rules['j'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '-', '-', 'n', ']', 'k' });
	rules['k'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '-', '-', 'o', ']', 'l' });
	rules['l'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '-', '-', 'p', ']' });
	rules['m'] = std::vector<char>({ 'f', 'F', 'n' });
	rules['n'] = std::vector<char>({ 'f', 'F', 'o' });
	rules['o'] = std::vector<char>({ 'f', 'F', 'p' });
	rules['p'] = std::vector<char>({ 'f', 'F' });
	rules['q'] = std::vector<char>({ 'r', 'f', 'F' });
	rules['r'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '+', '+', 'm', ']', 's' });
	rules['s'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '+', '+', 'n', ']', 't' });
	rules['t'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '+', '+', 'o', ']', 'u' });
	rules['u'] = std::vector<char>({ 'f', 'F', 'F', 'F', '[', '+', '+', 'p', ']' });
	rules['v'] = std::vector<char>({ 'F', 'v' });

	LSystem ls{ definitions, axiom, rules, M_PI / 15, unit_length };
	ls.write_instructions(depth);
	ls.draw("algae.obj");
}

void see_weed(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;
	definitions['['] = Command::PushState;
	definitions[']'] = Command::PopState;

	std::vector<char> axiom{ 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '-', '[', 'X', 'Y', ']', '+', '[', 'X', 'Y', ']' });
	rules['X'] = std::vector<char>({ '+', 'F', 'Y' });
	rules['Y'] = std::vector<char>({ '-', 'F', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 8, unit_length };
	ls.write_instructions(depth);
	ls.draw("see_weed.obj");
}

void tiles(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '+', 'F', '-', 'F', '+', 'F', '+', 'F', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("tiles.obj");
}

void triangle(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '-', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, 2 * M_PI / 3, unit_length };
	ls.write_instructions(depth);
	ls.draw("triangle.obj");
}

void quadratic_gosper(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ '-', 'Y', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', 'F', 'X', '-', 'Y', 'F', '-', 'Y', 'F', '+', 'F', 'X', '+', 'F', 'X', '-', 'Y', 'F', '-', 'Y', 'F', 'F', 'X', '+', 'Y', 'F', '+', 'F', 'X', 'F', 'X', 'Y', 'F', '-', 'F', 'X', '+', 'Y', 'F', '+', 'F', 'X', 'F', 'X', '+', 'Y', 'F', '-', 'F', 'X', 'Y', 'F', '-', 'Y', 'F', '-', 'F', 'X', '+', 'F', 'X', '+', 'Y', 'F', 'Y', 'F', '-' });
	rules['Y'] = std::vector<char>({ '+', 'F', 'X', 'F', 'X', '-', 'Y', 'F', '-', 'Y', 'F', '+', 'F', 'X', '+', 'F', 'X', 'Y', 'F', '+', 'F', 'X', '-', 'Y', 'F', 'Y', 'F', '-', 'F', 'X', '-', 'Y', 'F', '+', 'F', 'X', 'Y', 'F', 'Y', 'F', '-', 'F', 'X', '-', 'Y', 'F', 'F', 'X', '+', 'F', 'X', '+', 'Y', 'F', '-', 'Y', 'F', '-', 'F', 'X', '+', 'F', 'X', '+', 'Y', 'F', 'Y' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_gosper.obj");
}

void square_sierinski(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'X', 'F', '+', 'F', '+', 'X', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', 'F', '-', 'F', '+', 'F', '-', 'X', 'F', '+', 'F', '+', 'X', 'F', '-', 'F', '+', 'F', '-', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("square_sierinski.obj");
}

void crystal(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '+', 'F', '+', '+', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("crystal.obj");
}

void peano(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', 'F', 'Y', 'F', 'X', '+', 'F', '+', 'Y', 'F', 'X', 'F', 'Y', '-', 'F', '-', 'X', 'F', 'Y', 'F', 'X' });
	rules['Y'] = std::vector<char>({ 'Y', 'F', 'X', 'F', 'Y', '-', 'F', '-', 'X', 'F', 'Y', 'F', 'X', '+', 'F', '+', 'Y', 'F', 'X', 'F', 'Y' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("peano.obj");
}

void quadratic_snowflake(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '-', 'F', '+', 'F', '+', 'F', '-', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_snowflake.obj");
}

void quadratic_snowflake_square(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', 'F', '+', 'F', 'F', '+', 'F', 'F', '+', 'F', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', 'F', '-', 'F', '-', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_snowflake_square.obj");
}

void quadratic_koch_island_1(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', 'F', '-', 'F', '-', 'F', 'F', 'F', '+', 'F', '+', 'F', '-', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_koch_island_1.obj");
}

void quadratic_koch_island_2(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '-', 'F', 'F', '+', 'F', 'F', '+', 'F', '+', 'F', '-', 'F', '-', 'F', 'F', '+', 'F', '+', 'F', '-', 'F', '-', 'F', 'F', '-', 'F', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_koch_island_2.obj");
}

void quadratic_koch_island_3(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'X', '+', 'X', '+', 'X', '+', 'X', '+', 'X', '+', 'X', '+', 'X', '+', 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', '+', 'Y', 'F', '+', '+', 'Y', 'F', '-', 'F', 'X', '-', '-', 'F', 'X', 'F', 'X', '-', 'Y', 'F', '+', 'X' });
	rules['Y'] = std::vector<char>({ '-', 'F', 'X', '+', 'Y', 'F', 'Y', 'F', '+', '+', 'Y', 'F', '+', 'F', 'X', '-', '-', 'F', 'X', '-', 'Y', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length };
	ls.write_instructions(depth);
	ls.draw("quadratic_koch_island_3.obj");
}

void koch(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', 'F', '-', 'F', '-', 'F', 'F', '+', 'F', '+', 'F', '-', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("koch.obj");
}

void board(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '+', 'F', '+', 'F', '+', 'F', '+', 'F', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("board.obj");
}

void hilbert(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ '-', 'Y', 'F', '+', 'X', 'F', 'X', '+', 'F', 'Y', '-' });
	rules['Y'] = std::vector<char>({ '+', 'X', 'F', '-', 'Y', 'F', 'Y', '-', 'F', 'X', '+' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("hilbert.obj");
}

void sierpinski_arrowhead(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'Y', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'Y', 'F', '+', 'X', 'F', '+', 'Y' });
	rules['Y'] = std::vector<char>({ 'X', 'F', '-', 'Y', 'F', '-', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 3, unit_length };
	ls.write_instructions(depth);
	ls.draw("sierpinski_arrowhead.obj");
}

void koch_snowflake(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', '+', 'F', '+', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '-', 'F', '+', '+', 'F', '-', 'F' });

	LSystem ls{ definitions, axiom, rules, 72 * M_PI / 180, unit_length };
	ls.write_instructions(depth);
	ls.draw("koch_snowflake.obj");
}

void cross_1(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', 'F', 'F', '+', '+', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("cross_1.obj");
}

void cross_2(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', 'F', '-', 'F', '+', 'F', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("cross_2.obj");
}

void pentaplexity(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['|'] = Command::ReverseDirection;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', '+', 'F', '+', '+', 'F', '+', '+', 'F', '+', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', '+', '+', 'F', '+', '+', 'F', '|', 'F', '-', 'F', '+', '+', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 5, unit_length };
	ls.write_instructions(depth);
	ls.draw("pentaplexity.obj");
}

void rings(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '+', 'F', '+', 'F', '+', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ 'F', 'F', '+', 'F', '+', 'F', '+', 'F', '+', 'F', '+', 'F', '-', 'F' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("rings.obj");
}

void dragon(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', '+', 'Y', 'F', '+' });
	rules['Y'] = std::vector<char>({ '-', 'F', 'X', '-', 'Y' });

	LSystem ls{ definitions, axiom, rules, M_PI / 2, unit_length };
	ls.write_instructions(depth);
	ls.draw("dragon.obj");
}

void gosper(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'X', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', '+', 'Y', 'F', '+', '+', 'Y', 'F', '-', 'F', 'X', '-', '-', 'F', 'X', 'F', 'X', '-', 'Y', 'F', '+' });
	rules['Y'] = std::vector<char>({ '-', 'F', 'X', '+', 'Y', 'F', 'Y', 'F', '+', '+', 'Y', 'F', '+', 'F', 'X', '-', '-', 'F', 'X', '-', 'Y' });

	LSystem ls{ definitions, axiom, rules, M_PI / 3, unit_length };
	ls.write_instructions(depth);
	ls.draw("gosper.obj");
}

void levy(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F' };

	std::map<char, std::vector<char>> rules;
	rules['F'] = std::vector<char>({ '-', 'F', '+', '+', 'F', '-' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length };
	ls.write_instructions(depth);
	ls.draw("levy.obj");
}

void sierpinski(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ 'F', '-', '-', 'X', 'F', '-', '-', 'F', '-', '-', 'X', 'F' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', 'F', '+', 'F', '+', 'X', 'F', '-', '-', 'F', '-', '-', 'X', 'F', '+', 'F', '+', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length };
	ls.write_instructions(depth);
	ls.draw("sierpinski.obj");
}

void krishna_anklets(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ '-', 'X','-', '-', 'X' };

	std::map<char, std::vector<char>> rules;
	rules['X'] = std::vector<char>({ 'X', 'F', 'X', '-', '-', 'X', 'F', 'X' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length };
	ls.write_instructions(depth);
	ls.draw("krishna_anklets.obj");
}

void kolam(double unit_length, int depth)
{
	std::map<char, Command> definitions;
	definitions['F'] = Command::ForwardDraw;
	definitions['+'] = Command::TurnLeft;
	definitions['-'] = Command::TurnRight;

	std::vector<char> axiom{ '-', 'D', '-', '-', 'D' };

	std::map<char, std::vector<char>> rules;
	rules['A'] = std::vector<char>({ 'F', '+', '+', 'F', 'F', 'F', 'F', '-', '-', 'F', '-', '-', 'F', 'F', 'F', 'F', '+', '+', 'F', '+', '+', 'F', 'F', 'F', 'F', '-', '-', 'F' });
	rules['B'] = std::vector<char>({ 'F', '-', '-', 'F', 'F', 'F', 'F', '+', '+', 'F', '+', '+', 'F', 'F', 'F', 'F', '-', '-', 'F', '-', '-', 'F', 'F', 'F', 'F', '+', '+', 'F' });
	rules['C'] = std::vector<char>({ 'B', 'F', 'A', '-', '-', 'B', 'F', 'A' });
	rules['D'] = std::vector<char>({ 'C', 'F', 'C', '-', '-', 'C', 'F', 'C' });

	LSystem ls{ definitions, axiom, rules, M_PI / 4, unit_length };
	ls.write_instructions(depth);
	ls.draw("kolam.obj");
}

int main()
{
	one_way_grass(1 / 16.0, 6);
	xmas_tree(1 / 100.0, 17);
	bush(1 / 24.0, 7);
	dense_grass(1 / 5.0, 4);
	dense_tree(1 / 8.0, 4);
	wheat(1 / 3.0, 9);
	acacia(3.5, 9);
	one_way_tree(1 / 50.0, 8);
	algae(1 / 15.0, 13);
	see_weed(1 / 50.0, 8);
	tiles(1 / 6.0, 4);
	triangle(1 / 3.0, 6);
	quadratic_gosper(2 / 5.0, 2);
	square_sierinski(1 / 6.0, 4);
	crystal(1 / 24.0, 5);
	peano(1 / 8.0, 4);
	quadratic_snowflake(1 / 24.0, 5);
	quadratic_snowflake_square(1 / 16.0, 4);
	quadratic_koch_island_1(1 / 12.0, 3);
	quadratic_koch_island_2(1 / 40.0, 3);
	quadratic_koch_island_3(1 / 27.0, 3);
	koch(1 / 10.0, 3);
	board(1 / 8.0, 4);
	hilbert(1 / 6.0, 6);
	sierpinski_arrowhead(1 / 13.0, 7);
	koch_snowflake(1 / 12.0, 5);
	cross_1(1 / 8.0, 5);
	cross_2(1 / 9.0, 5);
	pentaplexity(1 / 8.0, 4);
	rings(1 / 14.0, 4);
	dragon(1 / 10.0, 12);
	gosper(1 / 2.0, 3);
	levy(1 / 6.0, 10);
	sierpinski(1 / 5.0, 4);
	krishna_anklets(1 / 4.0, 5);
	kolam(1 / 3.0, 3);
}