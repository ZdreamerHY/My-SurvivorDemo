#pragma once
#include <iostream>
#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>
#include <components/Components.hpp>


class SpatialGrid
{

private:
    float m_cellSize;       //网格的边长
    int m_cols;             //用来给列分区的

    std::unordered_map<int,std::vector<entt::entity>> m_cells;


    /*根据实体的位置来算位于桶的编号*/
    int hash(sf::Vector2f pos) const
    {
        int cx = static_cast<int>(std::floor(pos.x / m_cellSize));
        int cy = static_cast<int>(std::floor(pos.y / m_cellSize));
        return cx + cy * m_cols;      // cy 先取整，再乘 cols
    }



public:
    SpatialGrid(sf::Vector2f worldSize,float cellSize) :m_cellSize(cellSize),m_cols((worldSize.x/cellSize)+1)
    {
    }


    //实时更新实体位置时清空桶重新装
    void clear()
    {
        m_cells.clear();
    }

    void insert(entt::registry& reg)
    {
        auto enemyView=reg.view<EnemyTag,Transform>();
        for(auto[entity,enemy,transform]:enemyView.each())
        {
            int num=hash(transform.position);
            m_cells[num].push_back(entity);
        }
    }


    //计算并返回实体周围的目标实体
    void searchNeighbors(sf::Vector2f pos,std::vector<entt::entity>& result)
    {
        result.clear();
        int center=hash(pos);
        int x=pos.x/m_cellSize;
        int y=pos.y/m_cellSize;

        for(int i=-1;i<=1;i++)
        {
            for(int j=-1;j<=1;j++)
            {
                int target=center+m_cols*i+j;
                auto it=m_cells.find(target);
                if(it!=m_cells.end())
                {
                    result.insert(result.end(),it->second.begin(),it->second.end());
                }
            }
        }


        
    } 

};