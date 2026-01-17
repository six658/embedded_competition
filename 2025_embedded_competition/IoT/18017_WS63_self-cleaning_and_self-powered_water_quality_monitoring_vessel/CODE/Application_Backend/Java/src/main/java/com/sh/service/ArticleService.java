package com.sh.service;

import com.sh.pojo.Article;
import com.sh.pojo.ArticlePageDto;
import com.sh.pojo.PageBean;

public interface ArticleService {
    void add(Article article);

    PageBean<Article> list(ArticlePageDto articlePageDto);

    Article detail(Integer id);

    void update(Article article);

    void delete(Integer id);
}
