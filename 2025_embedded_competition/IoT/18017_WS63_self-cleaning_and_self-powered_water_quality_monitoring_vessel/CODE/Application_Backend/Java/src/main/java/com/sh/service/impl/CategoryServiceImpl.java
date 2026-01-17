package com.sh.service.impl;

import com.sh.mapper.ArticleMapper;
import com.sh.mapper.CategoryMapper;
import com.sh.pojo.Category;
import com.sh.service.CategoryService;
import com.sh.utils.ThreadLocalUtil;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Service;

import java.time.LocalDateTime;
import java.util.List;
import java.util.Map;

@Service
public class CategoryServiceImpl implements CategoryService {
    @Autowired
    private CategoryMapper categoryMapper;
    @Autowired
    private ArticleMapper articleMapper;
    @Override
    public void add(Category category) {
        Map m = ThreadLocalUtil.get();
        category.setCreateUser((Integer) m.get("id"));
        category.setCreateTime(LocalDateTime.now());
        category.setUpdateTime(LocalDateTime.now());
        categoryMapper.add(category);
    }

    @Override
    public List<Category> list() {
        Map m = ThreadLocalUtil.get();
        Integer id = (Integer) m.get("id");
        List<Category> list = categoryMapper.list(id);
        return list;
    }

    @Override
    public Category detail(Integer id) {
        Category category = categoryMapper.detail(id);
        return category;
    }

    @Override
    public void update(Category category) {
        category.setUpdateTime(LocalDateTime.now());
        categoryMapper.update(category);
    }

    @Override
    public void delete(Integer id) {
        categoryMapper.delete(id);
    }

    @Override
    public int count(Integer id) {
        return articleMapper.count(id);
    }
}
