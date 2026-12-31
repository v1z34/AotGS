#pragma once
#include "Characters.h"
#include <memory>
#include <vector>

class Player {
public:
    explicit Player(int id) : id_(id) {}
    int Id() const { return id_; }

    Hero& CreateHero(const HeroBlueprint& bp, sf::Vector2f pos) {
        if (!hero_) hero_.reset(new Hero(bp, pos, id_));
        return *hero_;
    }

    Hero& CreateHero(sf::Vector2f pos, sf::Color color) {
        if (!hero_) hero_.reset(new Hero(HeroBlueprint(), pos, id_));
        return *hero_;
    }

    Unit& CreateUnit(sf::Vector2f pos, sf::Color color, int level = 1) {
        units_.push_back(std::unique_ptr<Unit>(new Unit(pos, color, id_, level)));
        return *units_.back();
    }
	Unit& CreateCreep(sf::Vector2f pos, sf::Color color, const sf::String& name, int hp, int dmgMin, int dmgMax,
		float attackInterval, float attackRange, bool ranged, float moveSpeed, float projSpeed,
		int goldReward = 30, int xpReward = 45)
	{
	    Unit* u = new Unit(pos, color, id_, 1);
	    u->ConfigureCreep(name, hp, dmgMin, dmgMax,
	                      attackInterval, attackRange,
	                      ranged, moveSpeed, projSpeed,
	                      goldReward, xpReward);
	    units_.push_back(std::unique_ptr<Unit>(u));
	    return *units_.back();
	}


    Hero* GetHero() { return hero_.get(); }
    Hero* GetHero() const { return hero_.get(); }
    std::vector<std::unique_ptr<Unit> >& Units() { return units_; }

private:
    int id_;
    std::unique_ptr<Hero> hero_;
    std::vector<std::unique_ptr<Unit> > units_;
};